#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_iq.h"
#include "mi_isp_general.h"
#include "mi_isp_api_id.h"

MI_S32 MI_ISP_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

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

MI_S32 MI_ISP_AE_GetRgbIrHistoHwStats(MI_U32 DevId, MI_U32 Channel, MI_ISP_RGBIR_HISTO_HW_STATISTICS_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_HW_RGBIR_HISTO_STATS, MI_ISP_RGBIR_HISTO_HW_STATISTICS_t, data);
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

static MI_S32 MI_ISP_CUS3A_GetAESourceRaw(MI_U32 DevId, MI_U32 Channel, MI_U32 *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AE_SOURCE, MI_U32, data);
}

MI_S32 MI_ISP_CUS3A_SetAESource(MI_U32 DevId, MI_U32 Channel, CusAESource_e *data)
{
    MI_U32 u32Source = *data;

    MI_SETAPI(DevId, Channel, ID_API_CUS_AE_SOURCE, MI_U32, &u32Source);
}

MI_S32 MI_ISP_CUS3A_GetAESource(MI_U32 DevId, MI_U32 Channel, CusAESource_e *data)
{
    MI_U32 u32Source = 0;
    MI_S32 s32Ret = MI_ISP_CUS3A_GetAESourceRaw(DevId, Channel, &u32Source);

    *data = (CusAESource_e)u32Source;

    return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAeStatsPostProcessing(MI_U32 DevId, MI_U32 Channel, CusAeStatsPostProcessing_e *data)
{
    MI_U32 u32Type = *data;

    MI_SETAPI(DevId, Channel, ID_API_CUS_AE_STATS_POST_PROCESSING, MI_U32, &u32Type);
}

MI_S32 MI_ISP_CUS3A_SetAwbStatsPostProcessing(MI_U32 DevId, MI_U32 Channel, CusAwbStatsPostProcessing_e *data)
{
    MI_U32 u32Type = *data;

    MI_SETAPI(DevId, Channel, ID_API_CUS_AWB_STATS_POST_PROCESSING, MI_U32, &u32Type);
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

MI_S32 MI_ISP_CUS3A_SetAFFilter(MI_U32 DevId, MI_U32 Channel, CusAFFilter_t *data)
{
    MI_S32 s32Ret;
    CusAFFilter_Geo_t strTmp;

    memcpy(&strTmp, data, sizeof(CusAFFilter_t));
    s32Ret = MI_ISP_CUS3A_SetAFFilter_Geo(DevId, Channel, &strTmp);

    return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAFFilter_Geo(MI_U32 DevId, MI_U32 Channel, CusAFFilter_Geo_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_FILTER, CusAFFilter_Geo_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFFilter(MI_U32 DevId, MI_U32 Channel, CusAFFilter_t *data)
{
    MI_S32 s32Ret;
    CusAFFilter_Geo_t strTmp;

    s32Ret = MI_ISP_CUS3A_GetAFFilter_Geo(DevId, Channel, &strTmp);
    memcpy(data, &strTmp, sizeof(CusAFFilter_t));

    return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAFFilter_Geo(MI_U32 DevId, MI_U32 Channel, CusAFFilter_Geo_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_FILTER, CusAFFilter_Geo_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFFilterSq(MI_U32 DevId, MI_U32 Channel, CusAFFilterSq_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_FILTER_SQUARE, CusAFFilterSq_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFFilterSq(MI_U32 DevId, MI_U32 Channel, CusAFFilterSq_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_FILTER_SQUARE, CusAFFilterSq_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFRoiMode(MI_U32 DevId, MI_U32 Channel, CusAFRoiMode_t *data)
{
    MI_SETAPI(DevId, Channel, ID_API_CUS_AF_MODE, CusAFRoiMode_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFRoiMode(MI_U32 DevId, MI_U32 Channel, CusAFRoiMode_t *data)
{
    MI_GETAPI(DevId, Channel, ID_API_CUS_AF_MODE, CusAFRoiMode_t, data);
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

MI_S32 MI_ISP_SET_ALL(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    if ((ApiId >= ID_API_ISP_IQ_BASE && ApiId <= ID_API_ISP_AF_END) ||
        (ApiId >= ID_API_CALIBRATION_20_BASE && ApiId <= ID_API_PLUGIN_END))
    {
        ret = MI_ISP_ALGO_SET_ALL(DevId, Channel, ApiId, ApiLen, pApiBuf);
    }

    switch (ApiId)
    {
        case ID_API_CUS_AF_WINDOW:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFWindow, CusAFWin_t);
        }
        break;
        case ID_API_CUS_AF_FILTER:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFFilter, CusAFFilter_t);
        }
        break;
        case ID_API_CUS_AF_FILTER_SQUARE:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFFilterSq, CusAFFilterSq_t);
        }
        break;
        case ID_API_CUS_AF_MODE:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFRoiMode, CusAFRoiMode_t);
        }
        break;
        case ID_API_CUS_AF_YPARAM:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFYParam, CusAFYParam_t);
        }
        break;
        case ID_API_CUS_AF_SOURCE:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFSource, CusAFSource_e);
        }
        break;
        case ID_API_CUS_AF_PRE_FILTER:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFPreFilter, CusAFPreFilter_t);
        }
        break;
        case ID_API_CUS_AF_YMAP:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFYMap, CusAFYMap_t);
        }
        break;
        case ID_API_CUS_AF_LDG:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAFLdg, CusAFLdg_t);
        }
        break;
        case ID_API_CUS_AE_SOURCE:
        {
            MI_ISP_SET(MI_ISP_CUS3A_SetAESource, CusAESource_e);
        }
        break;
        case ID_API_ISP_DeBugLevel_AE:
        {
            MI_ISP_SET(MI_ISP_SetDebugLevel_AE, MI_S32);
        }
        break;
        case ID_API_ISP_DeBugLevel_AWB:
        {
            MI_ISP_SET(MI_ISP_SetDebugLevel_AWB, MI_S32);
        }
        break;
        case ID_API_ISP_DeBugLevel_AF:
        {
            MI_ISP_SET(MI_ISP_SetDebugLevel_AF, MI_S32);
        }
        break;
        default:
            break;
    }

    return ret;
}

MI_S32 MI_ISP_GET_ALL(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    if ((ApiId >= ID_API_ISP_IQ_BASE && ApiId <= ID_API_ISP_AF_END) ||
        (ApiId >= ID_API_CALIBRATION_20_BASE && ApiId <= ID_API_PLUGIN_END))
    {
        ret = MI_ISP_ALGO_GET_ALL(DevId, Channel, ApiId, ApiLen, pApiBuf);
    }

    switch (ApiId)
    {
        case ID_API_CUS_AF_STATS:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFStats, CusAFStats_t);
        }
        break;
        case ID_API_CUS_AF_WINDOW:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFWindow, CusAFWin_t);
        }
        break;
        case ID_API_CUS_AF_FILTER:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFFilter, CusAFFilter_t);
        }
        break;
        case ID_API_CUS_AF_FILTER_SQUARE:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFFilterSq, CusAFFilterSq_t);
        }
        break;
        case ID_API_CUS_AF_MODE:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFRoiMode, CusAFRoiMode_t);
        }
        break;
        case ID_API_CUS_AF_YPARAM:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFYParam, CusAFYParam_t);
        }
        break;
        case ID_API_CUS_AF_SOURCE:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFSource, CusAFSource_e);
        }
        break;
        case ID_API_CUS_AF_PRE_FILTER:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFPreFilter, CusAFPreFilter_t);
        }
        break;
        case ID_API_CUS_AF_YMAP:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFYMap, CusAFYMap_t);
        }
        break;
        case ID_API_CUS_AF_LDG:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAFLdg, CusAFLdg_t);
        }
        break;
        case ID_API_CUS_AE_SOURCE:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetAESource, CusAESource_e);
        }
        break;
        case ID_API_CUS_GET_IMAGE_RESOLUTION:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetImageResolution, CusImageResolution_t);
        }
        break;
        case ID_API_CUS_ENABLE_ISP_OUT_IMAGE:
        {
            MI_ISP_GET(MI_ISP_CUS3A_EnableISPOutImage, CusISPOutImage_t);
        }
        break;
        case ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT:
        {
            MI_ISP_GET(MI_ISP_CUS3A_GetISPOutImageCount, MI_U32);
        }
        break;
        case ID_API_ISP_DeBugLevel_AE:
        {
            MI_ISP_GET(MI_ISP_GetDebugLevel_AE, MI_S32);
        }
        break;
        case ID_API_ISP_DeBugLevel_AWB:
        {
            MI_ISP_GET(MI_ISP_GetDebugLevel_AWB, MI_S32);
        }
        break;
        case ID_API_ISP_DeBugLevel_AF:
        {
            MI_ISP_GET(MI_ISP_GetDebugLevel_AF, MI_S32);
        }
        break;
        default:
            break;
    }

    return ret;
}

MI_S32 MI_ISP_API_CmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, char *filepath, MI_U32 user_key)
{
    MI_S32 s32Ret = MI_ISP_OK;
    MI_U32 BIN_BUF_MAX_LEN;
    char *bindata_buf;
    FILE *iqfp;

    iqfp = fopen(filepath, "rb");
    if (iqfp == NULL)
    {
        printf("[%s][%s] File path does not exist. %s not found!\n", __FILE__, __FUNCTION__, filepath);
        return -1;
    }

    fseek(iqfp, 0, SEEK_END);
    BIN_BUF_MAX_LEN = ftell(iqfp);
    bindata_buf = MI_ISP_CALLOC(BIN_BUF_MAX_LEN, 1);
    fseek(iqfp, 0, SEEK_SET);
    memset(bindata_buf, 0, BIN_BUF_MAX_LEN);
    fread(bindata_buf, 1, BIN_BUF_MAX_LEN, iqfp);

    MI_ISP_ALGO_API_DisableAllApi(DevId, Channel);
    s32Ret = MI_ISP_ALGO_API_CmdLoadBinFile(DevId, Channel, (MI_U8 *)bindata_buf, user_key);
    if (s32Ret == MI_ISP_OK)
    {
        printf("******************** Load api bin Success - %s ********************\n", filepath);
    }
    else
    {
        printf("******************** Load api bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
    }

    MI_ISP_FREE(bindata_buf);
    fclose(iqfp);

    return s32Ret;
}

MI_S32 MI_ISP_API_CmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_ISP_CALI_ITEM_e eCaliItem, char *filepath)
{
    MI_S32 s32Ret = MI_ISP_OK;
    MI_U32 BIN_BUF_MAX_LEN;
    char *bindata_buf;
    FILE *iqfp;

    iqfp = fopen(filepath, "rb");
    if (iqfp == NULL)
    {
        printf("[%s][%s] File path does not exist. %s not found!\n", __FILE__, __FUNCTION__, filepath);
        return -1;
    }

    fseek(iqfp, 0, SEEK_END);
    BIN_BUF_MAX_LEN = ftell(iqfp);
    bindata_buf = MI_ISP_CALLOC(BIN_BUF_MAX_LEN, 1);
    fseek(iqfp, 0, SEEK_SET);
    memset(bindata_buf, 0, BIN_BUF_MAX_LEN);
    fread(bindata_buf, 1, BIN_BUF_MAX_LEN, iqfp);

    s32Ret = MI_ISP_ALGO_API_CmdLoadCaliData(DevId, Channel, (MI_U8 *)bindata_buf, BIN_BUF_MAX_LEN, eCaliItem);
    if (s32Ret == MI_ISP_OK)
    {
        printf("******************** Load calibration bin Success - %s  ********************\n", filepath);
    }
    else
    {
        printf("******************** Load calibration bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
    }

    MI_ISP_FREE(bindata_buf);
    fclose(iqfp);

    return s32Ret;
}

MI_ISP_ApiAgent_fp fpGetIspApiData[2][16];

MI_ISP_ApiAgent_fp fpSetIspApiData[2][16];

typedef struct
{
    MI_U32 u32FirstChn;
    MI_U32 u32Sync3AType;
} Sync3AMember_t;

static Sync3AMember_t g_astSync3AMember[2][16];

void _MI_ISP_SetSync3AGroup(MI_U32 Dev, MI_U32 u32FirstChn, MI_U32 u32ChnNum, MI_U32 u32Sync3AType)
{
    MI_U32 i;

    if (Dev >= 2)
        return;

    for (i = 0; i < 16; i++)
    {
        if (i > u32FirstChn && i < u32FirstChn + u32ChnNum)
        {
            g_astSync3AMember[Dev][i].u32FirstChn = u32FirstChn;
            g_astSync3AMember[Dev][i].u32Sync3AType = u32Sync3AType;
        }
        else if (g_astSync3AMember[Dev][i].u32FirstChn == u32FirstChn)
        {
            g_astSync3AMember[Dev][i].u32Sync3AType = E_MI_ISP_SYNC3A_NONE;
        }
    }
}

static MI_ISP_IQApiHeader_t *_MI_ISP_GetAgentHeader(MI_ISP_IQApiHeader_t *pstHeader, MI_ISP_IQApiHeader_t *pstFirstHeader)
{
    Sync3AMember_t *pstMember = &g_astSync3AMember[pstHeader->u32DevId][pstHeader->u32Channel];
    MI_U32 u32Type = 0;

    if (pstHeader->u32CtrlID >= ID_API_ISP_AE_BASE && pstHeader->u32CtrlID <= ID_API_ISP_AE_END)
        u32Type = E_MI_ISP_SYNC3A_AE;
    else if (pstHeader->u32CtrlID >= ID_API_ISP_AWB_BASE && pstHeader->u32CtrlID <= ID_API_ISP_AWB_END)
        u32Type = E_MI_ISP_SYNC3A_AWB;

    if (!(pstMember->u32Sync3AType & u32Type))
        return pstHeader;

    *pstFirstHeader = *pstHeader;
    pstFirstHeader->u32Channel = pstMember->u32FirstChn;

    return pstFirstHeader;
}

MI_S32 MI_ISP_RegisterIspApiAgent(MI_U32 Dev, MI_U32 Channel, MI_ISP_ApiAgent_fp fpApiSet, MI_ISP_ApiAgent_fp fpApiGet)
{
    if (Dev >= 2)
    {
        printf("[%s] error , Dev %d out of range.\n", __FUNCTION__, Dev);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (Channel >= 16)
    {
        printf("[%s] error , Channel %d out of range.\n", __FUNCTION__, Channel);
        return MI_ERR_ISP_INVALID_CHNID;
    }

    fpSetIspApiData[Dev][Channel] = fpApiSet;
    fpGetIspApiData[Dev][Channel] = fpApiGet;

    return MI_ISP_OK;
}

MI_S32 _MI_ISP_SetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_ISP_OK;
    MI_ISP_IQApiHeader_t stFirstHeader;
    MI_ISP_IQApiHeader_t *pstAgentHeader;
    MI_ISP_ApiAgent_fp fpAgent;

    if (pstIspDataHeader->u32DevId < 2 && pstIspDataHeader->u32Channel < 16)
    {
        pstAgentHeader = _MI_ISP_GetAgentHeader(pstIspDataHeader, &stFirstHeader);
        fpAgent = fpSetIspApiData[pstAgentHeader->u32DevId][pstAgentHeader->u32Channel];
        if (fpAgent != NULL)
        {
            s32Ret = fpAgent(pstAgentHeader, pVirData);

            if (s32Ret != MI_ERR_ISP_NOT_SUPPORT)
            {
                return s32Ret;
            }
        }
    }

    return MI_ISP_SetIQApiData(pstIspDataHeader, pVirData);
}

MI_S32 _MI_ISP_GetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_ISP_OK;
    MI_ISP_IQApiHeader_t stFirstHeader;
    MI_ISP_IQApiHeader_t *pstAgentHeader;
    MI_ISP_ApiAgent_fp fpAgent;

    if (pstIspDataHeader->u32DevId < 2 && pstIspDataHeader->u32Channel < 16)
    {
        pstAgentHeader = _MI_ISP_GetAgentHeader(pstIspDataHeader, &stFirstHeader);
        fpAgent = fpGetIspApiData[pstAgentHeader->u32DevId][pstAgentHeader->u32Channel];
        if (fpAgent != NULL)
        {
            s32Ret = fpAgent(pstAgentHeader, pVirData);

            if (s32Ret != MI_ERR_ISP_NOT_SUPPORT)
            {
                return s32Ret;
            }
        }
    }

    return MI_ISP_GetIQApiData(pstIspDataHeader, pVirData);
}
