#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_iq.h"
#include "isp_api_call.h"
#include "isp/mi_isp_api_id.h"

#undef MI_ISP_SET
#undef MI_ISP_GET
#define MI_ISP_SET(func, type)                                                             \
    if (ApiLen == sizeof(type))                                                            \
    {                                                                                      \
        ret = func(DevId, Channel, (type *)pApiBuf);                                       \
    }                                                                                      \
    else                                                                                   \
    {                                                                                      \
        printf("[%s][%s] APIID:%d error param \n", __FILE__, __func__, ApiId);             \
    }

#define MI_ISP_GET(func, type)                                                             \
    *ApiLen = sizeof(type);                                                                \
    ret = func(DevId, Channel, (type *)pApiBuf);

#ifndef CHIP_IFADO
MI_S32 MI_ISP_AE_GetAeHwAvgStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AE_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_HW_AVG_STATS, MI_ISP_AE_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AWB_GetAwbHwAvgStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AWB_HW_AVG_STATS, MI_ISP_AWB_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AWB_GetAwbHwAvgStatsShort(MI_U32 DevId, MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AWB_HW_AVG_STATS_SHORT, MI_ISP_AWB_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetHisto0HwStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_HW_HISTO_0_STATS, MI_ISP_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetHisto1HwStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_HW_HISTO_1_STATS, MI_ISP_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetHisto0HwStatsShort(MI_U32 DevId, MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_HW_SHORT_HISTO_0_STATS, MI_ISP_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetHisto1HwStatsShort(MI_U32 DevId, MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_HW_SHORT_HISTO_1_STATS, MI_ISP_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetRgbIrHistoHwStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_RGBIR_HISTO_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_HW_RGBIR_HISTO_STATS, MI_ISP_RGBIR_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetYuvHistoHwStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_YUV_HISTO_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_HW_YUV_HISTO_STATS, MI_ISP_YUV_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_CUS3A_InjectModeEnable(MI_U32 DevId, MI_U32 Channel, CusInject3AEnable_t *data)
{
    printf("[%s] Inject3A = %d\n", __FUNCTION__, data->bInject3A);

    MI_SETAPI(DevId, Channel, ID_API_CUS_INJECT3A_ENABLE, CusInject3AEnable_t, data);
}

MI_S32 MI_ISP_CUS3A_Enable(MI_U32 DevId, MI_U32 Channel, Cus3AEnable_t *data)
{
    printf("[%s] AE = %d, AWB = %d, AF = %d\n", __FUNCTION__, data->bAE, data->bAWB, data->bAF);

    MI_SETAPI(DevId, Channel, ID_API_CUS_3A_ENABLE, Cus3AEnable_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAeInitStatus(MI_U32 DevId, MI_U32 Channel, CusAEInitParam_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_GET_INIT_STATUS, CusAEInitParam_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAeStatus(MI_U32 DevId, MI_U32 Channel, CusAEInfo_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_GET_CUR_STATUS, CusAEInfo_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAeParam(MI_U32 DevId, MI_U32 Channel, CusAEResult_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AE_SET_PARAM, CusAEResult_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAwbStatus(MI_U32 DevId, MI_U32 Channel, CusAWBInfo_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AWB_GET_CUR_STATUS, CusAWBInfo_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAwbParam(MI_U32 DevId, MI_U32 Channel, CusAWBResult_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AWB_SET_PARAM, CusAWBResult_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAEWindowBlockNumber(MI_U32 DevId, MI_U32 Channel, MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AE_WINDOW_BLOCK_NUMBER, MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e, data);
}

MI_S32 MI_ISP_CUS3A_SetAEHistogramWindow(MI_U32 DevId, MI_U32 Channel, CusAEHistWin_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AE_HISTOGRAM_WINDOW, CusAEHistWin_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAWBSampling(MI_U32 DevId, MI_U32 Channel, CusAWBSample_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AWB_SAMPLING, CusAWBSample_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAECropSize(MI_U32 DevId, MI_U32 Channel, CusAEAWBCropSize_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AE_CROP_SIZE, CusAEAWBCropSize_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAWBCropSize(MI_U32 DevId, MI_U32 Channel, CusAEAWBCropSize_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AWB_CROP_SIZE, CusAEAWBCropSize_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFStats(MI_U32 DevId, MI_U32 Channel, CusAFStats_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_STATS, CusAFStats_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFWindow(MI_U32 DevId, MI_U32 Channel, CusAFWin_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_WINDOW, CusAFWin_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFWindow(MI_U32 DevId, MI_U32 Channel, CusAFWin_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_WINDOW, CusAFWin_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFWindowPixelCount(MI_U32 DevId, MI_U32 Channel, CusAFWinPxCnt_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_WINDOW_PIEXL_COUNT, CusAFWinPxCnt_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFFilter(MI_U32 DevId, MI_U32 Channel, CusAFFilter_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_FILTER, CusAFFilter_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFFilter(MI_U32 DevId, MI_U32 Channel, CusAFFilter_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_FILTER, CusAFFilter_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFFilterSq(MI_U32 DevId, MI_U32 Channel, CusAFFilterSq_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_FILTER_SQUARE, CusAFFilterSq_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFFilterSq(MI_U32 DevId, MI_U32 Channel, CusAFFilterSq_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_FILTER_SQUARE, CusAFFilterSq_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFBNR(MI_U32 DevId, MI_U32 Channel, CusAFBNR_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_BNR, CusAFBNR_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFBNR(MI_U32 DevId, MI_U32 Channel, CusAFBNR_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_BNR, CusAFBNR_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFYParam(MI_U32 DevId, MI_U32 Channel, CusAFYParam_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_YPARAM, CusAFYParam_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFYParam(MI_U32 DevId, MI_U32 Channel, CusAFYParam_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_YPARAM, CusAFYParam_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFPreFilter(MI_U32 DevId, MI_U32 Channel, CusAFPreFilter_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_PRE_FILTER, CusAFPreFilter_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFPreFilter(MI_U32 DevId, MI_U32 Channel, CusAFPreFilter_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_PRE_FILTER, CusAFPreFilter_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFFirFilter(MI_U32 DevId, MI_U32 Channel, CusAFFirFilter_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_FIR_FILTER, CusAFFirFilter_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFFirFilter(MI_U32 DevId, MI_U32 Channel, CusAFFirFilter_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_FIR_FILTER, CusAFFirFilter_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFYMap(MI_U32 DevId, MI_U32 Channel, CusAFYMap_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_YMAP, CusAFYMap_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFYMap(MI_U32 DevId, MI_U32 Channel, CusAFYMap_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_YMAP, CusAFYMap_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFLdg(MI_U32 DevId, MI_U32 Channel, CusAFLdg_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_LDG, CusAFLdg_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFLdg(MI_U32 DevId, MI_U32 Channel, CusAFLdg_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_LDG, CusAFLdg_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFPeakMode(MI_U32 DevId, MI_U32 Channel, CusAFPeakMode_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_PEAK_MODE, CusAFPeakMode_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFPeakMode(MI_U32 DevId, MI_U32 Channel, CusAFPeakMode_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_PEAK_MODE, CusAFPeakMode_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFGMode(MI_U32 DevId, MI_U32 Channel, CusAFGMode_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_G_MODE, CusAFGMode_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFGMode(MI_U32 DevId, MI_U32 Channel, CusAFGMode_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_G_MODE, CusAFGMode_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAfStatus(MI_U32 DevId, MI_U32 Channel, CusAFInfo_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_GET_CUR_STATUS, CusAFInfo_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAfParam(MI_U32 DevId, MI_U32 Channel, CusAfResult_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_SET_PARAM, CusAfResult_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFSource(MI_U32 DevId, MI_U32 Channel, CusAFSource_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_SOURCE, CusAFSource_e, data);
}

MI_S32 MI_ISP_CUS3A_GetAFSource(MI_U32 DevId, MI_U32 Channel, CusAFSource_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_SOURCE, CusAFSource_e, data);
}

MI_S32 MI_ISP_CUS3A_SetAESource(MI_U32 DevId, MI_U32 Channel, CusAESource_e *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AE_SOURCE, CusAESource_e, data);
}

MI_S32 MI_ISP_CUS3A_GetAESource(MI_U32 DevId, MI_U32 Channel, CusAESource_e *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_SOURCE, CusAESource_e, data);
}

MI_S32 MI_ISP_CUS3A_SetAWBSource(MI_U32 DevId, MI_U32 Channel, CusAWBSourceSeLe_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AWB_SOURCE, CusAWBSourceSeLe_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAWBSource(MI_U32 DevId, MI_U32 Channel, CusAWBSourceSeLe_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AWB_SOURCE, CusAWBSourceSeLe_t, data);
}

MI_S32 MI_ISP_CUS3A_GetInputSize(MI_U32 DevId, MI_U32 Channel, CusAEAWBCropSize_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_GET_INPUT_SIZE, CusAEAWBCropSize_t, data);
}

MI_S32 MI_ISP_CUS3A_GetImageResolution(MI_U32 DevId, MI_U32 Channel, CusImageResolution_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_GET_IMAGE_RESOLUTION, CusImageResolution_t, data);
}

MI_S32 MI_ISP_CUS3A_EnableISPOutImage(MI_U32 DevId, MI_U32 Channel, CusISPOutImage_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_ENABLE_ISP_OUT_IMAGE, CusISPOutImage_t, data);
}

MI_S32 MI_ISP_CUS3A_GetISPOutImageCount(MI_U32 DevId, MI_U32 Channel, MI_U32 *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT, MI_U32, data);
}

MI_S32 MI_ISP_CUS3A_CaptureHdrRawImage(MI_U32 DevId, MI_U32 Channel, CusHdrRawImage_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_CAPTURE_HDR_RAW_IMAGE, CusHdrRawImage_t, data);
}

MI_S32 MI_ISP_GetFrameMetaInfo(MI_U32 DevId, MI_U32 Channel, IspFrameMetaInfo_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_FRAME_META_INFO, IspFrameMetaInfo_t, data);
}

MI_S32 MI_ISP_ReadSensorData(MI_U32 DevId, MI_U32 Channel, CusSensorI2cParam_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_I2C_ACCESS, CusSensorI2cParam_t, data);
}

MI_S32 MI_ISP_WriteSensorData(MI_U32 DevId, MI_U32 Channel, CusSensorI2cParam_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_I2C_ACCESS, CusSensorI2cParam_t, data);
}

MI_S32 MI_ISP_GetIspRoot(MI_U32 DevId, MI_U32 Channel, MI_ISP_ROOT_PATH_T *data)
{
    MI_GETAPI(DevId, Channel, ID_API_COMMON_ISPROOT, MI_ISP_ROOT_PATH_T, data);
}

MI_S32 MI_ISP_SetDebugLevel_AE(MI_U32 DevId, MI_U32 Channel, MI_S32 *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_DeBugLevel_AE, MI_S32, data);
}

MI_S32 MI_ISP_GetDebugLevel_AE(MI_U32 DevId, MI_U32 Channel, MI_S32 *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_DeBugLevel_AE, MI_S32, data);
}

MI_S32 MI_ISP_SetDebugLevel_AWB(MI_U32 DevId, MI_U32 Channel, MI_S32 *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_DeBugLevel_AWB, MI_S32, data);
}

MI_S32 MI_ISP_GetDebugLevel_AWB(MI_U32 DevId, MI_U32 Channel, MI_S32 *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_DeBugLevel_AWB, MI_S32, data);
}

MI_S32 MI_ISP_SetDebugLevel_AF(MI_U32 DevId, MI_U32 Channel, MI_S32 *data)
{
    MI_SETAPI(DevId, Channel, ID_API_ISP_DeBugLevel_AF, MI_S32, data);
}

MI_S32 MI_ISP_GetDebugLevel_AF(MI_U32 DevId, MI_U32 Channel, MI_S32 *data)
{
    MI_GETAPI(DevId, Channel, ID_API_ISP_DeBugLevel_AF, MI_S32, data);
}

MI_S32 MI_ISP_SetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    if ((ApiId >= ID_API_ISP_IQ_BASE && ApiId <= ID_API_ISP_IQ_END)
        || (ApiId >= ID_API_ISP_AE_BASE && ApiId <= ID_API_ISP_AE_END)
        || (ApiId >= ID_API_ISP_AWB_BASE && ApiId <= ID_API_ISP_AWB_END)
        || (ApiId >= ID_API_ISP_AF_BASE && ApiId <= ID_API_ISP_AF_END)
        || (ApiId >= ID_API_CALIBRATION_20_BASE && ApiId <= ID_API_CALIBRATION_20_END)
        || (ApiId >= ID_API_MAINTOOL_BASE && ApiId <= ID_API_MAINTOOL_END)
        || (ApiId >= ID_API_PLUGIN_BASE && ApiId <= ID_API_PLUGIN_END))
    {
        ret = MI_ISP_IQ_SetAll(DevId, Channel, ApiId, ApiLen, pApiBuf);
    }

    switch (ApiId)
    {
        case ID_API_CUS_AF_WINDOW:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFWindow, CusAFWin_t);
            break;
        case ID_API_CUS_AF_FILTER:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFFilter, CusAFFilter_t);
            break;
        case ID_API_CUS_AF_FILTER_SQUARE:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFFilterSq, CusAFFilterSq_t);
            break;
        case ID_API_CUS_AF_YPARAM:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFYParam, CusAFYParam_t);
            break;
        case ID_API_CUS_AF_SOURCE:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFSource, CusAFSource_e);
            break;
        case ID_API_CUS_AF_PRE_FILTER:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFPreFilter, CusAFPreFilter_t);
            break;
        case ID_API_CUS_AF_YMAP:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFYMap, CusAFYMap_t);
            break;
        case ID_API_CUS_AF_LDG:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFLdg, CusAFLdg_t);
            break;
        case ID_API_CUS_AF_BNR:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFBNR, CusAFBNR_t);
            break;
        case ID_API_CUS_AF_PEAK_MODE:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFPeakMode, CusAFPeakMode_t);
            break;
        case ID_API_CUS_AF_G_MODE:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFGMode, CusAFGMode_t);
            break;
        case ID_API_CUS_AF_FIR_FILTER:
            MI_ISP_SET(MI_ISP_CUS3A_SetAFFirFilter, CusAFFirFilter_t);
            break;
        case ID_API_CUS_AE_SOURCE:
            MI_ISP_SET(MI_ISP_CUS3A_SetAESource, CusAESource_e);
            break;
        case ID_API_CUS_AWB_SOURCE:
            MI_ISP_SET(MI_ISP_CUS3A_SetAWBSource, CusAWBSourceSeLe_t);
            break;
        case ID_API_ISP_DeBugLevel_AE:
            MI_ISP_SET(MI_ISP_SetDebugLevel_AE, MI_S32);
            break;
        case ID_API_ISP_DeBugLevel_AF:
            MI_ISP_SET(MI_ISP_SetDebugLevel_AF, MI_S32);
            break;
        case ID_API_ISP_DeBugLevel_AWB:
            MI_ISP_SET(MI_ISP_SetDebugLevel_AWB, MI_S32);
            break;
        default:
            break;
    }

    return ret;
}

MI_S32 MI_ISP_GetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    if ((ApiId >= ID_API_ISP_IQ_BASE && ApiId <= ID_API_ISP_IQ_END)
        || (ApiId >= ID_API_ISP_AE_BASE && ApiId <= ID_API_ISP_AE_END)
        || (ApiId >= ID_API_ISP_AWB_BASE && ApiId <= ID_API_ISP_AWB_END)
        || (ApiId >= ID_API_ISP_AF_BASE && ApiId <= ID_API_ISP_AF_END)
        || (ApiId >= ID_API_CALIBRATION_20_BASE && ApiId <= ID_API_CALIBRATION_20_END)
        || (ApiId >= ID_API_MAINTOOL_BASE && ApiId <= ID_API_MAINTOOL_END)
        || (ApiId >= ID_API_PLUGIN_BASE && ApiId <= ID_API_PLUGIN_END))
    {
        ret = MI_ISP_IQ_GetAll(DevId, Channel, ApiId, ApiLen, pApiBuf);
    }

    switch (ApiId)
    {
        case ID_API_CUS_AF_STATS:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFStats, CusAFStats_t);
            break;
        case ID_API_CUS_AF_WINDOW:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFWindow, CusAFWin_t);
            break;
        case ID_API_CUS_AF_FILTER:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFFilter, CusAFFilter_t);
            break;
        case ID_API_CUS_AF_FILTER_SQUARE:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFFilterSq, CusAFFilterSq_t);
            break;
        case ID_API_CUS_GET_IMAGE_RESOLUTION:
            MI_ISP_GET(MI_ISP_CUS3A_GetImageResolution, CusImageResolution_t);
            break;
        case ID_API_CUS_ENABLE_ISP_OUT_IMAGE:
            MI_ISP_GET(MI_ISP_CUS3A_EnableISPOutImage, CusISPOutImage_t);
            break;
        case ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT:
            MI_ISP_GET(MI_ISP_CUS3A_GetISPOutImageCount, MI_U32);
            break;
        case ID_API_CUS_AF_YPARAM:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFYParam, CusAFYParam_t);
            break;
        case ID_API_CUS_AF_SOURCE:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFSource, CusAFSource_e);
            break;
        case ID_API_CUS_AF_PRE_FILTER:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFPreFilter, CusAFPreFilter_t);
            break;
        case ID_API_CUS_AF_YMAP:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFYMap, CusAFYMap_t);
            break;
        case ID_API_CUS_AF_LDG:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFLdg, CusAFLdg_t);
            break;
        case ID_API_CUS_AF_BNR:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFBNR, CusAFBNR_t);
            break;
        case ID_API_CUS_AF_PEAK_MODE:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFPeakMode, CusAFPeakMode_t);
            break;
        case ID_API_CUS_AF_WINDOW_PIEXL_COUNT:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFWindowPixelCount, CusAFWinPxCnt_t);
            break;
        case ID_API_CUS_AF_G_MODE:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFGMode, CusAFGMode_t);
            break;
        case ID_API_CUS_AF_FIR_FILTER:
            MI_ISP_GET(MI_ISP_CUS3A_GetAFFirFilter, CusAFFirFilter_t);
            break;
        case ID_API_CUS_AE_SOURCE:
            MI_ISP_GET(MI_ISP_CUS3A_GetAESource, CusAESource_e);
            break;
        case ID_API_CUS_AWB_SOURCE:
            MI_ISP_GET(MI_ISP_CUS3A_GetAWBSource, CusAWBSourceSeLe_t);
            break;
        case ID_API_ISP_DeBugLevel_AE:
            MI_ISP_GET(MI_ISP_GetDebugLevel_AE, MI_S32);
            break;
        case ID_API_ISP_DeBugLevel_AWB:
            MI_ISP_GET(MI_ISP_GetDebugLevel_AWB, MI_S32);
            break;
        case ID_API_ISP_DeBugLevel_AF:
            MI_ISP_GET(MI_ISP_GetDebugLevel_AF, MI_S32);
            break;
        default:
            break;
    }

    return ret;
}

#endif

#ifdef CHIP_IFORD
#include "cam_fs_wrapper.h"

/* The whole file in memory, NULL if it cannot be read. The caller frees the memory and closes the file */
static char *_MI_ISP_ReadFile(const char *pszFunc, const char *filepath, CamFsFd *ptFd, MI_U32 *pu32Size)
{
    CamFsFd tFd = NULL;
    char *pData;

    if (CamFsOpen(&tFd, filepath, CAM_FS_O_RDONLY, 0) != CAM_FS_OK)
    {
        CamOsPrintf("[%s][%s] File path does not exist. %s not found!\n", __FILE__, pszFunc, filepath);
        return NULL;
    }

    *pu32Size = CamFsSeek(tFd, 0, CAM_FS_SEEK_END);
    pData = CamOsMemCalloc(*pu32Size, 1);
    if (pData == NULL)
    {
        CamOsPrintf("[%s][%s] Memory allocate fail. Size: %d!\n", __FILE__, pszFunc, *pu32Size);
        CamFsClose(tFd);
        return NULL;
    }
    CamFsSeek(tFd, 0, CAM_FS_SEEK_SET);
    CamFsRead(tFd, pData, *pu32Size);
    *ptFd = tFd;

    return pData;
}

#define fclose CamFsClose
#endif

MI_S32 MI_ISP_ApiCmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, char *filepath, MI_U32 user_key)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 binBufMaxLen;
    char *binDataBuf;
#ifdef CHIP_IFORD
    CamFsFd iqfp;

    binDataBuf = _MI_ISP_ReadFile(__FUNCTION__, filepath, &iqfp, &binBufMaxLen);
    if (binDataBuf == NULL)
        return -1;
#else
    FILE *iqfp;

    iqfp = fopen(filepath, "rb");
    if (iqfp == NULL)
    {
        printf("[%s][%s] File path does not exist. %s not found!\n", __FILE__, __FUNCTION__, filepath);
        return -1;
    }

    fseek(iqfp, 0, SEEK_END);
    binBufMaxLen = ftell(iqfp);
    binDataBuf = calloc(binBufMaxLen, 1);
    if (binDataBuf == NULL)
    {
        fclose(iqfp);
        return -1;
    }
    fseek(iqfp, 0, SEEK_SET);
    memset(binDataBuf, 0, binBufMaxLen);
    fread(binDataBuf, 1, binBufMaxLen, iqfp);
#endif

    if (binBufMaxLen < sizeof(MI_ISP_IQ_ApiBinFile_t)
        || ((MI_ISP_IQ_ApiBinFile_t *)binDataBuf)->u32DataLen > binBufMaxLen - sizeof(MI_ISP_IQ_ApiBinFile_t))
    {
        free(binDataBuf);
        fclose(iqfp);
        return -1;
    }

    MI_ISP_IQ_ApiDisableAll(DevId, Channel);
    s32Ret = MI_ISP_IQ_ApiCmdLoadBinFile(DevId, Channel, (MI_U8 *)binDataBuf, user_key);
    if (s32Ret != MI_SUCCESS)
        printf("******************** Load api bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
    else
        printf("******************** Load api bin Success - %s ********************\n", filepath);

    free(binDataBuf);
    fclose(iqfp);

    return s32Ret;
}

MI_S32 MI_ISP_ApiCmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CaliItem_e eCaliItem, char *filepath)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 binBufMaxLen;
    char *binDataBuf;
#ifdef CHIP_IFORD
    CamFsFd iqfp;

    binDataBuf = _MI_ISP_ReadFile(__FUNCTION__, filepath, &iqfp, &binBufMaxLen);
    if (binDataBuf == NULL)
        return -1;
#else
    FILE *iqfp;

    iqfp = fopen(filepath, "rb");
    if (iqfp == NULL)
    {
        printf("[%s][%s] File path does not exist. %s not found!\n", __FILE__, __FUNCTION__, filepath);
        return -1;
    }

    fseek(iqfp, 0, SEEK_END);
    binBufMaxLen = ftell(iqfp);
    binDataBuf = calloc(binBufMaxLen, 1);
    if (binDataBuf == NULL)
    {
        fclose(iqfp);
        return -1;
    }
    fseek(iqfp, 0, SEEK_SET);
    memset(binDataBuf, 0, binBufMaxLen);
    fread(binDataBuf, 1, binBufMaxLen, iqfp);
#endif

    s32Ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, (MI_U8 *)binDataBuf, binBufMaxLen, eCaliItem);
    if (s32Ret != MI_SUCCESS)
        printf("******************** Load calibration bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
    else
        printf("******************** Load calibration bin Success - %s  ********************\n", filepath);

    free(binDataBuf);
    fclose(iqfp);

    return s32Ret;
}

MI_ISP_API_AGENT_FP g_fpGetIspApiData[2][16];
MI_ISP_API_AGENT_FP g_fpSetIspApiData[2][16];

MI_S32 MI_ISP_RegisterIspApiAgent(MI_U32 Dev, MI_U32 Channel, MI_ISP_API_AGENT_FP fpApiSet,
                                  MI_ISP_API_AGENT_FP fpApiGet)
{
    if (Channel < 16 && Dev < 2)
    {
        g_fpSetIspApiData[Dev][Channel] = fpApiSet;
        g_fpGetIspApiData[Dev][Channel] = fpApiGet;
        return 0;
    }

    printf("[%s] error , Channel %d out of range.\n", __FUNCTION__, Channel);
    return 6;
}

#ifdef CHIP_IFADO
#include "mi_isp.h"
#include "mi_sys_share.h"

#ifdef CHIP_IFORD
#define MI_ISP_CHECK_RUN_ENV()                                                                \
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;                                    \
                                                                                              \
    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)                                   \
        return MI_ERR_ISP_NOT_SUPPORT
#define MI_ISP_NEEDS_BUFFER (eRunEnv == E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
#else
#define MI_ISP_CHECK_RUN_ENV()
#define MI_ISP_NEEDS_BUFFER MI_SYS_IsBesideRtos()
#endif

typedef MI_S32 (*MI_ISP_IQApiData_FP)(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

/* An RTOS beside Linux reaches the data only in a buffer of the driver. */
static MI_S32 _MI_ISP_RtosApiData(MI_ISP_IQApiData_FP fpApiData, MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData,
                                  MI_BOOL bGet)
{
    MI_S32 s32Ret;
    MI_U32 u32Size = (pstIspDataHeader->u32DataLen + 63) & ~63u;
    void *pBuffer = NULL;

    s32Ret = MI_ISP_Alloc_IQDataBuf(u32Size, &pBuffer);
    if (s32Ret != MI_SUCCESS)
    {
        printf("[%s] no buffer of %u bytes\n", __FUNCTION__, u32Size);
        return s32Ret;
    }

    memcpy(pBuffer, pVirData, pstIspDataHeader->u32DataLen);
    MI_SYS_FlushInvCache(pBuffer, u32Size);
    s32Ret = fpApiData(pstIspDataHeader, pBuffer);
    if (bGet)
        memcpy(pVirData, pBuffer, pstIspDataHeader->u32DataLen);
    MI_ISP_Free_IQDataBuf(pBuffer);

    return s32Ret;
}
#endif

MI_S32 MI_ISP_GENERAL_SetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_SUCCESS;

#ifdef CHIP_IFADO
    MI_ISP_CHECK_RUN_ENV();
    if (MI_ISP_NEEDS_BUFFER)
        return _MI_ISP_RtosApiData(MI_ISP_SetIQApiData, pstIspDataHeader, pVirData, FALSE);

#endif
    if (pstIspDataHeader->u32DevId < 2 && pstIspDataHeader->u32Channel < 16
        && g_fpSetIspApiData[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel])
    {
        s32Ret = g_fpSetIspApiData[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel](pstIspDataHeader,
                                                                                             pVirData);
        if (s32Ret != MI_ERR_ISP_NOT_SUPPORT)
            return s32Ret;
    }

    return MI_ISP_SetIQApiData(pstIspDataHeader, pVirData);
}

MI_S32 MI_ISP_GENERAL_GetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_SUCCESS;

#ifdef CHIP_IFADO
    MI_ISP_CHECK_RUN_ENV();
    if (MI_ISP_NEEDS_BUFFER)
        return _MI_ISP_RtosApiData(MI_ISP_GetIQApiData, pstIspDataHeader, pVirData, TRUE);

#endif
    if (pstIspDataHeader->u32DevId < 2 && pstIspDataHeader->u32Channel < 16
        && g_fpGetIspApiData[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel])
    {
        s32Ret = g_fpGetIspApiData[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel](pstIspDataHeader,
                                                                                             pVirData);
        if (s32Ret != MI_ERR_ISP_NOT_SUPPORT)
            return s32Ret;
    }

    return MI_ISP_GetIQApiData(pstIspDataHeader, pVirData);
}
