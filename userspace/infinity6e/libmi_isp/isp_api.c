#define MI_MODULE_NAME "isp"

#include <stdlib.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_3a_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_vpe_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_isp.h"
#include "mi_isp_general.h"
#include "mi_isp_iq.h"
#include "mi_isp_api_id.h"
#include "mi_syscall.h"

#define MI_ISP_SETAPI(ApiFuncId, type, data)                                    \
    MI_S32                s32Ret = MI_SUCCESS;                                \
    MI_VPE_IspApiHeader_t stIspApiHeader;                                     \
                                                                              \
    stIspApiHeader.u32HeadSize = sizeof(MI_VPE_IspApiHeader_t);               \
    stIspApiHeader.u32DataLen  = sizeof(type);                                \
    stIspApiHeader.u32CtrlID   = ApiFuncId;                                   \
    stIspApiHeader.u32Channel  = Channel;                                     \
    stIspApiHeader.s32Ret      = 0;                                           \
    stIspApiHeader.s32Ret      = _MI_ISP_SetIspApiData(&stIspApiHeader, data); \
    s32Ret                     = stIspApiHeader.s32Ret;                       \
    return s32Ret

#define MI_ISP_GETAPI(ApiFuncId, type, data)                                    \
    MI_S32                s32Ret = MI_SUCCESS;                                \
    MI_VPE_IspApiHeader_t stIspApiHeader;                                     \
                                                                              \
    stIspApiHeader.u32HeadSize = sizeof(MI_VPE_IspApiHeader_t);               \
    stIspApiHeader.u32DataLen  = sizeof(type);                                \
    stIspApiHeader.u32CtrlID   = ApiFuncId;                                   \
    stIspApiHeader.u32Channel  = Channel;                                     \
    stIspApiHeader.s32Ret      = 0;                                           \
    stIspApiHeader.s32Ret      = _MI_ISP_GetIspApiData(&stIspApiHeader, data); \
    s32Ret                     = stIspApiHeader.s32Ret;                       \
    return s32Ret

#define MI_ISP_SET_PARAM(func, type)                                                \
    if (ApiLen != sizeof(type))                                               \
    {                                                                         \
        printf("[%s][%s] APIID:%d error param \n", "pudding/isp_api.c", __FUNCTION__, ApiId); \
        break;                                                                \
    }                                                                         \
    ret = func(Channel, (type *)pApiBuf)

#define MI_ISP_GET_PARAM(func, type) \
    *ApiLen = sizeof(type);    \
    ret     = func(Channel, (type *)pApiBuf)

MI_ISP_ApiAgent_fp fpGetIspApiData[16];
MI_ISP_ApiAgent_fp fpSetIspApiData[16];

MI_S32 MI_ISP_AE_GetAeHwAvgStats(MI_U32 Channel, MI_ISP_AE_HW_STATISTICS_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AE_HW_AVG_STATS, MI_ISP_AE_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AWB_GetAwbHwAvgStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AWB_HW_AVG_STATS, MI_ISP_AWB_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AWB_GetAwbHwAvgStatsShort(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AWB_HW_AVG_STATS_SHORT, MI_ISP_AWB_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetHisto0HwStats(MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AE_HW_HISTO_0_STATS, MI_ISP_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetHisto1HwStats(MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AE_HW_HISTO_1_STATS, MI_ISP_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_AE_GetRgbIrHistoHwStats(MI_U32 Channel, MI_ISP_RGBIR_HISTO_HW_STATISTICS_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AE_HW_RGBIR_HISTO_STATS, MI_ISP_RGBIR_HISTO_HW_STATISTICS_t, data);
}

MI_S32 MI_ISP_CUS3A_Enable(MI_U32 Channel, Cus3AEnable_t *data)
{
    MI_VPE_IspApiHeader_t stIspApiHeader;

    printf("[%s] AE = %d, AWB = %d, AF = %d\n", __FUNCTION__, data->bAE, data->bAWB, data->bAF);
    MI_S32 s32Ret = 0;
    stIspApiHeader.u32HeadSize = 20;
    stIspApiHeader.u32DataLen = 3;
    stIspApiHeader.u32CtrlID = 11784;
    stIspApiHeader.u32Channel = Channel;
    stIspApiHeader.s32Ret = 0;
    stIspApiHeader.s32Ret = _MI_ISP_SetIspApiData(&stIspApiHeader, data);
    s32Ret = stIspApiHeader.s32Ret;
    return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAeInitStatus(MI_U32 Channel, CusAEInitParam_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AE_GET_INIT_STATUS, CusAEInitParam_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAeStatus(MI_U32 Channel, CusAEInfo_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AE_GET_CUR_STATUS, CusAEInfo_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAeParam(MI_U32 Channel, CusAEResult_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AE_SET_PARAM, CusAEResult_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAwbStatus(MI_U32 Channel, CusAWBInfo_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AWB_GET_CUR_STATUS, CusAWBInfo_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAwbParam(MI_U32 Channel, CusAWBResult_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AWB_SET_PARAM, CusAWBResult_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAEWindowBlockNumber(MI_U32 Channel, MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AE_WINDOW_BLOCK_NUMBER, MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e, data);
}

MI_S32 MI_ISP_CUS3A_SetAEHistogramWindow(MI_U32 Channel, CusAEHistWin_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AE_HISTOGRAM_WINDOW, CusAEHistWin_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAWBSampling(MI_U32 Channel, CusAWBSample_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AWB_SAMPLING, CusAWBSample_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAECropSize(MI_U32 Channel, CusAEAWBCropSize_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AE_CROP_SIZE, CusAEAWBCropSize_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAWBCropSize(MI_U32 Channel, CusAEAWBCropSize_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AWB_CROP_SIZE, CusAEAWBCropSize_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFStats(MI_U32 Channel, CusAFStats_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AF_STATS, CusAFStats_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFWindow(MI_U32 Channel, CusAFWin_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AF_WINDOW, CusAFWin_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFWindow(MI_U32 Channel, CusAFWin_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AF_WINDOW, CusAFWin_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFFilter(MI_U32 Channel, CusAFFilter_t *data)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CusAFFilter_Geo_t strTmp;

    memcpy(&strTmp, data, sizeof(CusAFFilter_t));
    s32Ret = MI_ISP_CUS3A_SetAFFilter_Geo(Channel, &strTmp);
    return s32Ret;
}

MI_S32 MI_ISP_CUS3A_SetAFFilter_Geo(MI_U32 Channel, CusAFFilter_Geo_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AF_FILTER, CusAFFilter_Geo_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFFilter(MI_U32 Channel, CusAFFilter_t *data)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CusAFFilter_Geo_t strTmp;

    s32Ret = MI_ISP_CUS3A_GetAFFilter_Geo(Channel, &strTmp);
    memcpy(data, &strTmp, sizeof(CusAFFilter_t));
    return s32Ret;
}

MI_S32 MI_ISP_CUS3A_GetAFFilter_Geo(MI_U32 Channel, CusAFFilter_Geo_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AF_FILTER, CusAFFilter_Geo_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFFilterSq(MI_U32 Channel, CusAFFilterSq_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AF_FILTER_SQUARE, CusAFFilterSq_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFFilterSq(MI_U32 Channel, CusAFFilterSq_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AF_FILTER_SQUARE, CusAFFilterSq_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFRoiMode(MI_U32 Channel, CusAFRoiMode_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AF_MODE, CusAFRoiMode_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFRoiMode(MI_U32 Channel, CusAFRoiMode_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AF_MODE, CusAFRoiMode_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFYParam(MI_U32 Channel, CusAFYParam_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AF_YPARAM, CusAFYParam_t, data);
}

MI_S32 MI_ISP_CUS3A_GetAFYParam(MI_U32 Channel, CusAFYParam_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AF_YPARAM, CusAFYParam_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAFSource(MI_U32 Channel, CusAFSource_e *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AF_SOURCE, CusAFSource_e, data);
}

MI_S32 MI_ISP_CUS3A_GetAFSource(MI_U32 Channel, CusAFSource_e *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AF_SOURCE, CusAFSource_e, data);
}

MI_S32 MI_ISP_CUS3A_GetAfStatus(MI_U32 Channel, CusAFInfo_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_AF_GET_CUR_STATUS, CusAFInfo_t, data);
}

MI_S32 MI_ISP_CUS3A_SetAfParam(MI_U32 Channel, CusAfResult_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_AF_SET_PARAM, CusAfResult_t, data);
}

MI_S32 MI_ISP_CUS3A_GetImageResolution(MI_U32 Channel, CusImageResolution_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_GET_IMAGE_RESOLUTION, CusImageResolution_t, data);
}

MI_S32 MI_ISP_CUS3A_EnableISPOutImage(MI_U32 Channel, CusISPOutImage_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_ENABLE_ISP_OUT_IMAGE, CusISPOutImage_t, data);
}

MI_S32 MI_ISP_CUS3A_GetISPOutImageCount(MI_U32 Channel, MI_U32 *data)
{
    MI_ISP_GETAPI(ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT, MI_U32, data);
}

MI_S32 MI_ISP_CUS3A_CaptureHdrRawImage(MI_U32 Channel, CusHdrRawImage_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_CAPTURE_HDR_RAW_IMAGE, CusHdrRawImage_t, data);
}

MI_S32 MI_ISP_GetFrameMetaInfo(MI_U32 Channel, IspFrameMetaInfo_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_FRAME_META_INFO, IspFrameMetaInfo_t, data);
}

MI_S32 MI_ISP_ReadSensorData(MI_U32 Channel, CusSensorI2cParam_t *data)
{
    MI_ISP_GETAPI(ID_API_CUS_I2C_ACCESS, CusSensorI2cParam_t, data);
}

MI_S32 MI_ISP_WriteSensorData(MI_U32 Channel, CusSensorI2cParam_t *data)
{
    MI_ISP_SETAPI(ID_API_CUS_I2C_ACCESS, CusSensorI2cParam_t, data);
}

MI_S32 MI_ISP_GetIspRoot(MI_U32 Channel, MI_ISP_ROOT_PATH_T *data)
{
    MI_ISP_GETAPI(ID_API_COMMON_ISPROOT, MI_ISP_ROOT_PATH_T, data);
}

MI_S32 MI_ISP_SetDebugLevel_AE(MI_U32 Channel, MI_S32 *data)
{
    MI_ISP_SETAPI(ID_API_ISP_DeBugLevel_AE, MI_S32, data);
}

MI_S32 MI_ISP_GetDebugLevel_AE(MI_U32 Channel, MI_S32 *data)
{
    MI_ISP_GETAPI(ID_API_ISP_DeBugLevel_AE, MI_S32, data);
}

MI_S32 MI_ISP_SetDebugLevel_AWB(MI_U32 Channel, MI_S32 *data)
{
    MI_ISP_SETAPI(ID_API_ISP_DeBugLevel_AWB, MI_S32, data);
}

MI_S32 MI_ISP_GetDebugLevel_AWB(MI_U32 Channel, MI_S32 *data)
{
    MI_ISP_GETAPI(ID_API_ISP_DeBugLevel_AWB, MI_S32, data);
}

MI_S32 MI_ISP_SetDebugLevel_AF(MI_U32 Channel, MI_S32 *data)
{
    MI_ISP_SETAPI(ID_API_ISP_DeBugLevel_AF, MI_S32, data);
}

MI_S32 MI_ISP_GetDebugLevel_AF(MI_U32 Channel, MI_S32 *data)
{
    MI_ISP_GETAPI(ID_API_ISP_DeBugLevel_AF, MI_S32, data);
}

MI_S32 MI_ISP_SET_ALL(int Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    if ((ApiId >= ID_API_ISP_IQ_BASE && ApiId < ID_API_ISP_AE_BASE) || (ApiId >= ID_API_ISP_AE_BASE && ApiId < ID_API_ISP_AWB_BASE) || (ApiId >= ID_API_ISP_AWB_BASE && ApiId < ID_API_ISP_AF_BASE) || (ApiId >= ID_API_ISP_AF_BASE && ApiId < ID_API_ISP_OTHER_BASE) || (ApiId >= ID_API_CALIBRATION_20_BASE && ApiId < ID_API_MAINTOOL_BASE) || (ApiId >= ID_API_MAINTOOL_BASE && ApiId < ID_API_PLUGIN_BASE) || (ApiId >= ID_API_PLUGIN_BASE && ApiId < ID_API_CUS3A_BASE))
    {
        ret = MI_ISP_ALGO_SET_ALL(Channel, ApiId, ApiLen, pApiBuf);
    }

    switch (ApiId)
    {
        case ID_API_CUS_AF_WINDOW:
            MI_ISP_SET_PARAM(MI_ISP_CUS3A_SetAFWindow, CusAFWin_t);
            break;
        case ID_API_CUS_AF_FILTER:
            MI_ISP_SET_PARAM(MI_ISP_CUS3A_SetAFFilter, CusAFFilter_t);
            break;
        case ID_API_CUS_AF_FILTER_SQUARE:
            MI_ISP_SET_PARAM(MI_ISP_CUS3A_SetAFFilterSq, CusAFFilterSq_t);
            break;
        case ID_API_CUS_AF_MODE:
            MI_ISP_SET_PARAM(MI_ISP_CUS3A_SetAFRoiMode, CusAFRoiMode_t);
            break;
        case ID_API_CUS_AF_YPARAM:
            MI_ISP_SET_PARAM(MI_ISP_CUS3A_SetAFYParam, CusAFYParam_t);
            break;
        case ID_API_ISP_DeBugLevel_AE:
            MI_ISP_SET_PARAM(MI_ISP_SetDebugLevel_AE, MI_S32);
            break;
        case ID_API_ISP_DeBugLevel_AWB:
            MI_ISP_SET_PARAM(MI_ISP_SetDebugLevel_AWB, MI_S32);
            break;
        case ID_API_ISP_DeBugLevel_AF:
            MI_ISP_SET_PARAM(MI_ISP_SetDebugLevel_AF, MI_S32);
        default:
            break;
    }
    return ret;
}

MI_S32 MI_ISP_GET_ALL(int Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf)
{
    MI_S32 ret = -1;

    if ((ApiId >= ID_API_ISP_IQ_BASE && ApiId < ID_API_ISP_AE_BASE) || (ApiId >= ID_API_ISP_AE_BASE && ApiId < ID_API_ISP_AWB_BASE) || (ApiId >= ID_API_ISP_AWB_BASE && ApiId < ID_API_ISP_AF_BASE) || (ApiId >= ID_API_ISP_AF_BASE && ApiId < ID_API_ISP_OTHER_BASE) || (ApiId >= ID_API_CALIBRATION_20_BASE && ApiId < ID_API_MAINTOOL_BASE) || (ApiId >= ID_API_MAINTOOL_BASE && ApiId < ID_API_PLUGIN_BASE) || (ApiId >= ID_API_PLUGIN_BASE && ApiId < ID_API_CUS3A_BASE))
    {
        ret = MI_ISP_ALGO_GET_ALL(Channel, ApiId, ApiLen, pApiBuf);
    }

    switch (ApiId)
    {
        case ID_API_CUS_AF_STATS:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_GetAFStats, CusAFStats_t);
            break;
        case ID_API_CUS_AF_WINDOW:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_GetAFWindow, CusAFWin_t);
            break;
        case ID_API_CUS_AF_FILTER:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_GetAFFilter, CusAFFilter_t);
            break;
        case ID_API_CUS_AF_FILTER_SQUARE:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_GetAFFilterSq, CusAFFilterSq_t);
            break;
        case ID_API_CUS_AF_MODE:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_GetAFRoiMode, CusAFRoiMode_t);
            break;
        case ID_API_CUS_AF_YPARAM:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_GetAFYParam, CusAFYParam_t);
            break;
        case ID_API_CUS_GET_IMAGE_RESOLUTION:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_GetImageResolution, CusImageResolution_t);
            break;
        case ID_API_CUS_ENABLE_ISP_OUT_IMAGE:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_EnableISPOutImage, CusISPOutImage_t);
            break;
        case ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT:
            MI_ISP_GET_PARAM(MI_ISP_CUS3A_GetISPOutImageCount, MI_U32);
            break;
        case ID_API_ISP_DeBugLevel_AE:
            MI_ISP_GET_PARAM(MI_ISP_GetDebugLevel_AE, MI_S32);
            break;
        case ID_API_ISP_DeBugLevel_AWB:
            MI_ISP_GET_PARAM(MI_ISP_GetDebugLevel_AWB, MI_S32);
            break;
        case ID_API_ISP_DeBugLevel_AF:
            MI_ISP_GET_PARAM(MI_ISP_GetDebugLevel_AF, MI_S32);
        default:
            break;
    }
    return ret;
}

/* A setting reads as many bytes as its structure has: a file that ends early reads zeros here. */
#define BIN_BUF_TAIL 0x10000

/* The file with zeros behind it, or NULL if it has less than u32MinLen bytes or cannot be read. */
static char *_MI_ISP_ReadBinFile(FILE *fp, MI_U32 u32MinLen, MI_U32 *pu32Len)
{
    char *buf = NULL;
    long len = -1;

    if (fseek(fp, 0, SEEK_END) == 0)
    {
        len = ftell(fp);
    }
    if (len < (long)u32MinLen || len > 0x1000000 || fseek(fp, 0, SEEK_SET) != 0)
    {
        return NULL;
    }
    buf = calloc(len + BIN_BUF_TAIL, 1);
    if (buf != NULL && fread(buf, 1, len, fp) != (size_t)len)
    {
        free(buf);
        buf = NULL;
    }
    *pu32Len = len;
    return buf;
}

MI_S32 MI_ISP_API_CmdLoadBinFile(MI_U32 Channel, char *filepath, MI_U32 user_key)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 BIN_BUF_MAX_LEN = 1024;
    char *bindata_buf = NULL;
    FILE *iqfp = fopen(filepath, "rb");

    if (iqfp != NULL)
    {
        bindata_buf = _MI_ISP_ReadBinFile(iqfp, sizeof(MI_ISP_API_BIN_FILE_t), &BIN_BUF_MAX_LEN);
        if (bindata_buf == NULL || ((MI_ISP_API_BIN_FILE_t *)bindata_buf)->u32DataLen > BIN_BUF_MAX_LEN - sizeof(MI_ISP_API_BIN_FILE_t))
        {
            printf("[%s] %s cannot be read or is cut short!\n", __FUNCTION__, filepath);
            free(bindata_buf);
            fclose(iqfp);
            return -1;
        }
        s32Ret = MI_ISP_ALGO_API_DisableAllApi(Channel);
        s32Ret = MI_ISP_ALGO_API_CmdLoadBinFile(Channel, bindata_buf, user_key);
        if (s32Ret != MI_SUCCESS)
        {
            printf("******************** Load api bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
        }
        else
        {
            printf("******************** Load api bin Success - %s ********************\n", filepath);
        }
        if (bindata_buf != NULL)
        {
            free(bindata_buf);
            bindata_buf = NULL;
        }
    }
    else
    {
        s32Ret = -1;
        printf("[%s][%s] File path does not exist. %s not found!\n", "pudding/isp_api.c", __FUNCTION__, filepath);
    }
    if (iqfp != NULL)
    {
        fclose(iqfp);
        iqfp = NULL;
    }
    return s32Ret;
}

MI_S32 MI_ISP_API_CmdLoadCaliData(MI_U32 Channel, MI_ISP_CALI_ITEM_e eCaliItem, char *filepath)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 BIN_BUF_MAX_LEN = 1024;
    char *bindata_buf = NULL;
    FILE *iqfp = fopen(filepath, "rb");

    if (iqfp != NULL)
    {
        bindata_buf = _MI_ISP_ReadBinFile(iqfp, 20, &BIN_BUF_MAX_LEN);
        if (bindata_buf == NULL)
        {
            printf("[%s] %s cannot be read or is cut short!\n", __FUNCTION__, filepath);
            fclose(iqfp);
            return -1;
        }
        s32Ret = MI_ISP_ALGO_API_CmdLoadCaliData(Channel, bindata_buf, BIN_BUF_MAX_LEN, eCaliItem);
        if (s32Ret != MI_SUCCESS)
        {
            printf("******************** Load calibration bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
        }
        else
        {
            printf("******************** Load calibration bin Success - %s  ********************\n", filepath);
        }
        if (bindata_buf != NULL)
        {
            free(bindata_buf);
            bindata_buf = NULL;
        }
    }
    else
    {
        s32Ret = -1;
        printf("[%s][%s] File path does not exist. %s not found!\n", "pudding/isp_api.c", __FUNCTION__, filepath);
    }
    if (iqfp != NULL)
    {
        fclose(iqfp);
        iqfp = NULL;
    }
    return s32Ret;
}

MI_S32 MI_ISP_RegisterIspApiAgent(MI_U32 Channel, MI_ISP_ApiAgent_fp fpApiSet, MI_ISP_ApiAgent_fp fpApiGet)
{
    if (Channel <= 15)
    {
        fpSetIspApiData[Channel] = fpApiSet;
        fpGetIspApiData[Channel] = fpApiGet;
        return 0;
    }
    CamOsPrintf("[%s] error , Channel %d out of range.\n", __FUNCTION__, Channel);
    return 6;
}

MI_S32 _MI_ISP_SetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstIspDataHeader->u32Channel <= 15 && fpSetIspApiData[pstIspDataHeader->u32Channel] != NULL)
    {
        s32Ret = fpSetIspApiData[pstIspDataHeader->u32Channel](pstIspDataHeader, pVirData);
        if (s32Ret != MI_ERR_VPE_NOT_SUPPORT)
        {
            return s32Ret;
        }
    }
    return MI_VPE_SetIspApiData(pstIspDataHeader, pVirData);
}

MI_S32 _MI_ISP_GetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstIspDataHeader->u32Channel <= 15 && fpGetIspApiData[pstIspDataHeader->u32Channel] != NULL)
    {
        s32Ret = fpGetIspApiData[pstIspDataHeader->u32Channel](pstIspDataHeader, pVirData);
        if (s32Ret != MI_ERR_VPE_NOT_SUPPORT)
        {
            return s32Ret;
        }
    }
    return MI_VPE_GetIspApiData(pstIspDataHeader, pVirData);
}
