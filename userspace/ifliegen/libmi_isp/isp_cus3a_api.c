#define MI_ISP_FILE_NAME "isp_cus3a_api.c"

#include "isp_api_def.h"
#include "isp/mi_isp_api_id.h"
#include "cam_fs_wrapper.h"
#include "mi_sys_env.h"
#include "mi_isp_hw_dep_datatype.h"
#include "mi_isp_iq.h"
#include "mi_isp_cus3a_api.h"

MI_ISP_API_AGENT_FP g_fpGetIspApiData[2][16];
MI_ISP_API_AGENT_FP g_fpSetIspApiData[2][16];

MI_S32 MI_ISP_RegisterIspApiAgent(MI_U32 Dev, MI_U32 Channel, MI_ISP_API_AGENT_FP fpApiSet,
                                  MI_ISP_API_AGENT_FP fpApiGet)
{
    if (Channel < 16 && Dev < 2)
    {
        g_fpSetIspApiData[Dev][Channel] = fpApiSet;
        g_fpGetIspApiData[Dev][Channel] = fpApiGet;
        return MI_SUCCESS;
    }

    CamOsPrintf("[%s] error , Channel %d out of range.\n", __FUNCTION__, Channel);

    return E_MI_ERR_NULL_PTR;
}

static MI_S32 _MI_ISP_DualOsApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData, MI_BOOL bSet,
                                    const char *pszFunc)
{
    MI_S32 s32Ret;
    MI_U32 u32Size    = CAM_OS_ALIGN_UP(pstIspDataHeader->u32DataLen, 64);
    void * pIspBuffer = NULL;

    s32Ret = MI_ISP_Alloc_IQDataBuf(u32Size, &pIspBuffer);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("[%s][%s] alloc %d error\n", MI_ISP_FILE_NAME, pszFunc, u32Size);
        return s32Ret;
    }

    CamOsMemcpy(pIspBuffer, pVirData, pstIspDataHeader->u32DataLen);
    MI_SYS_FlushInvCache(pIspBuffer, u32Size);
    if (bSet)
    {
        s32Ret = MI_ISP_SetIQApiData(pstIspDataHeader, pIspBuffer);
    }
    else
    {
        s32Ret = MI_ISP_GetIQApiData(pstIspDataHeader, pIspBuffer);
        CamOsMemcpy(pVirData, pIspBuffer, pstIspDataHeader->u32DataLen);
    }
    MI_ISP_Free_IQDataBuf(pIspBuffer);

    return s32Ret;
}

static MI_S32 _MI_ISP_AgentApiData(MI_ISP_API_AGENT_FP (*pafpAgent)[16], MI_ISP_IQApiHeader_t *pstIspDataHeader,
                                   void *pVirData)
{
    MI_ISP_API_AGENT_FP fpAgent = NULL;

    if (pstIspDataHeader->u32DevId < 2 && pstIspDataHeader->u32Channel < 16)
        fpAgent = pafpAgent[pstIspDataHeader->u32DevId][pstIspDataHeader->u32Channel];

    return fpAgent ? fpAgent(pstIspDataHeader, pVirData) : MI_ERR_ISP_NOT_SUPPORT;
}

MI_S32 MI_ISP_GENERAL_SetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32          s32Ret;
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_NOT_SUPPORT;

    switch (eRunEnv)
    {
        case E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE:
            return _MI_ISP_DualOsApiData(pstIspDataHeader, pVirData, TRUE, __FUNCTION__);
        case E_MI_SYS_RUN_ON_LINUX_USER_SIDE:
        case E_MI_SYS_RUN_ON_LINUX_KERNEL_SIDE:
            s32Ret = _MI_ISP_AgentApiData(g_fpSetIspApiData, pstIspDataHeader, pVirData);
            return s32Ret != MI_ERR_ISP_NOT_SUPPORT ? s32Ret : MI_ISP_SetIQApiData(pstIspDataHeader, pVirData);
        default:
            return MI_ERR_ISP_NOT_SUPPORT;
    }
}

MI_S32 MI_ISP_GENERAL_GetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32          s32Ret;
    MI_SYS_RunEnv_e eRunEnv = E_MI_SYS_RUN_ENV_INVALID;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return MI_ERR_ISP_NOT_SUPPORT;

    switch (eRunEnv)
    {
        case E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE:
            return _MI_ISP_DualOsApiData(pstIspDataHeader, pVirData, FALSE, __FUNCTION__);
        case E_MI_SYS_RUN_ON_LINUX_USER_SIDE:
        case E_MI_SYS_RUN_ON_LINUX_KERNEL_SIDE:
            s32Ret = _MI_ISP_AgentApiData(g_fpGetIspApiData, pstIspDataHeader, pVirData);
            return s32Ret != MI_ERR_ISP_NOT_SUPPORT ? s32Ret : MI_ISP_GetIQApiData(pstIspDataHeader, pVirData);
        default:
            return MI_ERR_ISP_NOT_SUPPORT;
    }
}

MI_ISP_API_GET(MI_ISP_AE_GetAeHwAvgStats, MI_ISP_AE_HW_STATISTICS_t, ID_API_CUS_AE_HW_AVG_STATS)
MI_ISP_API_GET(MI_ISP_AWB_GetAwbHwAvgStats, MI_ISP_AWB_HW_STATISTICS_t, ID_API_CUS_AWB_HW_AVG_STATS)
MI_ISP_API_GET(MI_ISP_AWB_GetAwbHwAvgStatsShort, MI_ISP_AWB_HW_STATISTICS_t, ID_API_CUS_AWB_HW_AVG_STATS_SHORT)
MI_ISP_API_GET(MI_ISP_AE_GetHisto0HwStats, MI_ISP_HISTO_HW_STATISTICS_t, ID_API_CUS_AE_HW_HISTO_0_STATS)
MI_ISP_API_GET(MI_ISP_AE_GetHisto1HwStats, MI_ISP_HISTO_HW_STATISTICS_t, ID_API_CUS_AE_HW_HISTO_1_STATS)
MI_ISP_API_GET(MI_ISP_AE_GetHisto0HwStatsShort, MI_ISP_HISTO_HW_STATISTICS_t, ID_API_CUS_AE_HW_SHORT_HISTO_0_STATS)
MI_ISP_API_GET(MI_ISP_AE_GetHisto1HwStatsShort, MI_ISP_HISTO_HW_STATISTICS_t, ID_API_CUS_AE_HW_SHORT_HISTO_1_STATS)
MI_ISP_API_GET(MI_ISP_AE_GetRgbIrHistoHwStats, MI_ISP_RGBIR_HISTO_HW_STATISTICS_t, ID_API_CUS_AE_HW_RGBIR_HISTO_STATS)
MI_ISP_API_GET(MI_ISP_AE_GetYuvHistoHwStats, MI_ISP_YUV_HISTO_HW_STATISTICS_t, ID_API_CUS_AE_HW_YUV_HISTO_STATS)
MI_ISP_API_SET(MI_ISP_CUS3A_InjectModeEnable, CusInject3AEnable_t, ID_API_CUS_INJECT3A_ENABLE)

MI_S32 MI_ISP_CUS3A_Enable(MI_U32 DevId, MI_U32 Channel, Cus3AEnable_t *data)
{
    CamOsPrintf("[%s][%d][%d] AE = %d, AWB = %d, AF = %d\n", __FUNCTION__, DevId, Channel, data->bAE, data->bAWB, data->bAF);

    MI_SETAPI(DevId, Channel, ID_API_CUS_3A_ENABLE, Cus3AEnable_t, data);
}

MI_ISP_API_GET(MI_ISP_CUS3A_GetAeInitStatus, CusAEInitParam_t, ID_API_CUS_AE_GET_INIT_STATUS)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAeStatus, CusAEInfo_t, ID_API_CUS_AE_GET_CUR_STATUS)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAeParam, CusAEResult_t, ID_API_CUS_AE_SET_PARAM)
MI_ISP_API_SET(MI_ISP_CUS3A_SetSnrRegInfo, CusUserSnrRegInfo_t, ID_API_CUS_SET_SNR_REG_INFO)
MI_ISP_API_GET(MI_ISP_CUS3A_GetSnrRegInfo, CusUserSnrRegInfo_t, ID_API_CUS_GET_SNR_REG_INFO)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAwbStatus, CusAWBInfo_t, ID_API_CUS_AWB_GET_CUR_STATUS)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAwbParam, CusAWBResult_t, ID_API_CUS_AWB_SET_PARAM)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAEWindowBlockNumber, MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e, ID_API_CUS_AE_WINDOW_BLOCK_NUMBER)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAEHistogramWindow, CusAEHistWin_t, ID_API_CUS_AE_HISTOGRAM_WINDOW)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAWBSampling, CusAWBSample_t, ID_API_CUS_AWB_SAMPLING)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAECropSize, CusAEAWBCropSize_t, ID_API_CUS_AE_CROP_SIZE)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAWBCropSize, CusAEAWBCropSize_t, ID_API_CUS_AWB_CROP_SIZE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFStats, CusAFStats_t, ID_API_CUS_AF_STATS)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFWindow, CusAFWin_t, ID_API_CUS_AF_WINDOW)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFWindow, CusAFWin_t, ID_API_CUS_AF_WINDOW)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFWindowPixelCount, CusAFWinPxCnt_t, ID_API_CUS_AF_WINDOW_PIEXL_COUNT)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFFilter, CusAFFilter_t, ID_API_CUS_AF_FILTER)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFFilter, CusAFFilter_t, ID_API_CUS_AF_FILTER)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFFilterSq, CusAFFilterSq_t, ID_API_CUS_AF_FILTER_SQUARE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFFilterSq, CusAFFilterSq_t, ID_API_CUS_AF_FILTER_SQUARE)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFBNR, CusAFBNR_t, ID_API_CUS_AF_BNR)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFBNR, CusAFBNR_t, ID_API_CUS_AF_BNR)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFYParam, CusAFYParam_t, ID_API_CUS_AF_YPARAM)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFYParam, CusAFYParam_t, ID_API_CUS_AF_YPARAM)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFPreFilter, CusAFPreFilter_t, ID_API_CUS_AF_PRE_FILTER)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFPreFilter, CusAFPreFilter_t, ID_API_CUS_AF_PRE_FILTER)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFFirFilter, CusAFFirFilter_t, ID_API_CUS_AF_FIR_FILTER)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFFirFilter, CusAFFirFilter_t, ID_API_CUS_AF_FIR_FILTER)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFYMap, CusAFYMap_t, ID_API_CUS_AF_YMAP)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFYMap, CusAFYMap_t, ID_API_CUS_AF_YMAP)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFLdg, CusAFLdg_t, ID_API_CUS_AF_LDG)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFLdg, CusAFLdg_t, ID_API_CUS_AF_LDG)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFPeakMode, CusAFPeakMode_t, ID_API_CUS_AF_PEAK_MODE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFPeakMode, CusAFPeakMode_t, ID_API_CUS_AF_PEAK_MODE)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFGMode, CusAFGMode_t, ID_API_CUS_AF_G_MODE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFGMode, CusAFGMode_t, ID_API_CUS_AF_G_MODE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAfStatus, CusAFInfo_t, ID_API_CUS_AF_GET_CUR_STATUS)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAfParam, CusAfResult_t, ID_API_CUS_AF_SET_PARAM)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAFSource, CusAFSource_e, ID_API_CUS_AF_SOURCE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAFSource, CusAFSource_e, ID_API_CUS_AF_SOURCE)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAESource, CusAESource_e, ID_API_CUS_AE_SOURCE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAESource, CusAESource_e, ID_API_CUS_AE_SOURCE)
MI_ISP_API_SET(MI_ISP_CUS3A_SetHISTOSource, CusHISTOSource_e, ID_API_CUS_HISTO_SOURCE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetHISTOSource, CusHISTOSource_e, ID_API_CUS_HISTO_SOURCE)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAWBSource, CusAWBSourceExposure_t, ID_API_CUS_AWB_SOURCE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetAWBSource, CusAWBSourceExposure_t, ID_API_CUS_AWB_SOURCE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetInputSize, CusAEAWBCropSize_t, ID_API_CUS_GET_INPUT_SIZE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetImageResolution, CusImageResolution_t, ID_API_CUS_GET_IMAGE_RESOLUTION)
MI_ISP_API_SET(MI_ISP_CUS3A_EnableISPOutImage, CusISPOutImage_t, ID_API_CUS_ENABLE_ISP_OUT_IMAGE)
MI_ISP_API_GET(MI_ISP_CUS3A_GetISPOutImageCount, MI_U32, ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT)
MI_ISP_API_SET(MI_ISP_CUS3A_CaptureHdrRawImage, CusHdrRawImage_t, ID_API_CUS_CAPTURE_HDR_RAW_IMAGE)
MI_ISP_API_GET(MI_ISP_GetFrameMetaInfo, IspFrameMetaInfo_t, ID_API_CUS_FRAME_META_INFO)
MI_ISP_API_GET(MI_ISP_ReadSensorData, CusSensorI2cParam_t, ID_API_CUS_I2C_ACCESS)
MI_ISP_API_SET(MI_ISP_WriteSensorData, CusSensorI2cParam_t, ID_API_CUS_I2C_ACCESS)
MI_ISP_API_GET(MI_ISP_GetIspRoot, MI_ISP_ROOT_PATH_T, ID_API_COMMON_ISPROOT)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAeStatsPostProcessing, CusAeStatsPostProcessing_e, ID_API_CUS_AE_STATS_POST_PROCESSING)
MI_ISP_API_SET(MI_ISP_CUS3A_SetAwbStatsPostProcessing, CusAwbStatsPostProcessing_e, ID_API_CUS_AWB_STATS_POST_PROCESSING)
MI_ISP_API_GET(MI_ISP_CUS3A_GetDoAeCount, MI_U32, ID_API_CUS_DO_AE_COUNT)
MI_ISP_API_SET(MI_ISP_SetDebugLevel_AE, MI_S32, ID_API_ISP_DeBugLevel_AE)
MI_ISP_API_GET(MI_ISP_GetDebugLevel_AE, MI_S32, ID_API_ISP_DeBugLevel_AE)
MI_ISP_API_SET(MI_ISP_SetDebugLevel_AWB, MI_S32, ID_API_ISP_DeBugLevel_AWB)
MI_ISP_API_GET(MI_ISP_GetDebugLevel_AWB, MI_S32, ID_API_ISP_DeBugLevel_AWB)
MI_ISP_API_SET(MI_ISP_SetDebugLevel_AF, MI_S32, ID_API_ISP_DeBugLevel_AF)
MI_ISP_API_GET(MI_ISP_GetDebugLevel_AF, MI_S32, ID_API_ISP_DeBugLevel_AF)

static const MI_ISP_ApiEntry_t g_astCus3aSetTbl[] = {
    MI_ISP_API_ENTRY(ID_API_CUS_AF_WINDOW, MI_ISP_CUS3A_SetAFWindow, CusAFWin_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_FILTER, MI_ISP_CUS3A_SetAFFilter, CusAFFilter_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_FILTER_SQUARE, MI_ISP_CUS3A_SetAFFilterSq, CusAFFilterSq_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_YPARAM, MI_ISP_CUS3A_SetAFYParam, CusAFYParam_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_SOURCE, MI_ISP_CUS3A_SetAFSource, CusAFSource_e),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_PRE_FILTER, MI_ISP_CUS3A_SetAFPreFilter, CusAFPreFilter_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_YMAP, MI_ISP_CUS3A_SetAFYMap, CusAFYMap_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_LDG, MI_ISP_CUS3A_SetAFLdg, CusAFLdg_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_BNR, MI_ISP_CUS3A_SetAFBNR, CusAFBNR_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_PEAK_MODE, MI_ISP_CUS3A_SetAFPeakMode, CusAFPeakMode_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_G_MODE, MI_ISP_CUS3A_SetAFGMode, CusAFGMode_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_FIR_FILTER, MI_ISP_CUS3A_SetAFFirFilter, CusAFFirFilter_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AE_SOURCE, MI_ISP_CUS3A_SetAESource, CusAESource_e),
    MI_ISP_API_ENTRY(ID_API_CUS_AWB_SOURCE, MI_ISP_CUS3A_SetAWBSource, CusAWBSourceExposure_t),
    MI_ISP_API_ENTRY(ID_API_CUS_HISTO_SOURCE, MI_ISP_CUS3A_SetHISTOSource, CusHISTOSource_e),
    MI_ISP_API_ENTRY(ID_API_ISP_DeBugLevel_AE, MI_ISP_SetDebugLevel_AE, MI_S32),
    MI_ISP_API_ENTRY(ID_API_ISP_DeBugLevel_AWB, MI_ISP_SetDebugLevel_AWB, MI_S32),
    MI_ISP_API_ENTRY(ID_API_ISP_DeBugLevel_AF, MI_ISP_SetDebugLevel_AF, MI_S32),
};

static const MI_ISP_ApiEntry_t g_astCus3aGetTbl[] = {
    MI_ISP_API_ENTRY(ID_API_CUS_AE_GET_INIT_STATUS, MI_ISP_CUS3A_GetAeInitStatus, CusAEInitParam_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_STATS, MI_ISP_CUS3A_GetAFStats, CusAFStats_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_WINDOW, MI_ISP_CUS3A_GetAFWindow, CusAFWin_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_FILTER, MI_ISP_CUS3A_GetAFFilter, CusAFFilter_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_FILTER_SQUARE, MI_ISP_CUS3A_GetAFFilterSq, CusAFFilterSq_t),
    MI_ISP_API_ENTRY(ID_API_CUS_GET_IMAGE_RESOLUTION, MI_ISP_CUS3A_GetImageResolution, CusImageResolution_t),
    MI_ISP_API_ENTRY(ID_API_CUS_ENABLE_ISP_OUT_IMAGE, MI_ISP_CUS3A_EnableISPOutImage, CusISPOutImage_t),
    MI_ISP_API_ENTRY(ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT, MI_ISP_CUS3A_GetISPOutImageCount, MI_U32),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_YPARAM, MI_ISP_CUS3A_GetAFYParam, CusAFYParam_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_SOURCE, MI_ISP_CUS3A_GetAFSource, CusAFSource_e),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_PRE_FILTER, MI_ISP_CUS3A_GetAFPreFilter, CusAFPreFilter_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_YMAP, MI_ISP_CUS3A_GetAFYMap, CusAFYMap_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_LDG, MI_ISP_CUS3A_GetAFLdg, CusAFLdg_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_BNR, MI_ISP_CUS3A_GetAFBNR, CusAFBNR_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_PEAK_MODE, MI_ISP_CUS3A_GetAFPeakMode, CusAFPeakMode_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_WINDOW_PIEXL_COUNT, MI_ISP_CUS3A_GetAFWindowPixelCount, CusAFWinPxCnt_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_G_MODE, MI_ISP_CUS3A_GetAFGMode, CusAFGMode_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AF_FIR_FILTER, MI_ISP_CUS3A_GetAFFirFilter, CusAFFirFilter_t),
    MI_ISP_API_ENTRY(ID_API_CUS_AE_SOURCE, MI_ISP_CUS3A_GetAESource, CusAESource_e),
    MI_ISP_API_ENTRY(ID_API_CUS_AWB_SOURCE, MI_ISP_CUS3A_GetAWBSource, CusAWBSourceExposure_t),
    MI_ISP_API_ENTRY(ID_API_CUS_HISTO_SOURCE, MI_ISP_CUS3A_GetHISTOSource, CusHISTOSource_e),
    MI_ISP_API_ENTRY(ID_API_ISP_DeBugLevel_AE, MI_ISP_GetDebugLevel_AE, MI_S32),
    MI_ISP_API_ENTRY(ID_API_ISP_DeBugLevel_AWB, MI_ISP_GetDebugLevel_AWB, MI_S32),
    MI_ISP_API_ENTRY(ID_API_ISP_DeBugLevel_AF, MI_ISP_GetDebugLevel_AF, MI_S32),
};

MI_S32 MI_ISP_CUS3A_GetMultiAFStats(MI_U32 DevId, MI_U32 Channel, CusAFStats_t *data, MI_U32 cnt)
{
    MI_ISP_IQApiHeader_t stIspApiHeader;

    stIspApiHeader.u32HeadSize = sizeof(MI_ISP_IQApiHeader_t);
    stIspApiHeader.u32DataLen  = cnt * sizeof(CusAFStats_t);
    stIspApiHeader.u32CtrlID   = ID_API_CUS_AF_STATS;
    stIspApiHeader.u32DevId    = DevId;
    stIspApiHeader.u32Channel  = Channel;
    stIspApiHeader.s32Ret      = 0;

    return MI_ISP_GENERAL_GetIspApiData(&stIspApiHeader, data);
}

static MI_S32 _MI_ISP_ReadFile(const char *pszFunc, const char *filepath, const char *pszSpace, MI_U8 **ppData,
                               MI_U32 *pu32Size)
{
    CamFsFd iqfp = NULL;
    MI_S32  s32Size;
    MI_U8 * pData;

    if (CamFsOpen(&iqfp, filepath, CAM_FS_O_RDONLY, 0) != CAM_FS_OK)
    {
        CamOsPrintf("[%s][%s] File path does not exist. %s not found!\n", MI_ISP_FILE_NAME, pszFunc, filepath);
        return -1;
    }

    s32Size = CamFsSeek(iqfp, 0, CAM_FS_SEEK_END);
    pData   = s32Size > 0 ? CamOsMemCalloc(s32Size, 1) : NULL;
    if (!pData)
    {
        CamOsPrintf("[%s][%s] Memory allocate %sfail. Size: %d!\n", MI_ISP_FILE_NAME, pszFunc, pszSpace, s32Size);
        CamFsClose(iqfp);
        return -1;
    }
    CamFsSeek(iqfp, 0, CAM_FS_SEEK_SET);
    CamFsRead(iqfp, pData, s32Size);
    CamFsClose(iqfp);

    *ppData   = pData;
    *pu32Size = s32Size;

    return MI_SUCCESS;
}

MI_S32 MI_ISP_ApiCmdLoadBinFile(MI_U32 DevId, MI_U32 Channel, char *filepath, MI_U32 user_key)
{
    MI_S32 s32Ret;
    MI_U32 binBufMaxLen;
    MI_U8 *binDataBuf;

    s32Ret = _MI_ISP_ReadFile(__FUNCTION__, filepath, "", &binDataBuf, &binBufMaxLen);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    MI_ISP_IQ_ApiDisableAll(DevId, Channel);
    if (binBufMaxLen < sizeof(MI_ISP_IQ_ApiBinFile_t)
        || ((MI_ISP_IQ_ApiBinFile_t *)binDataBuf)->u32DataLen > binBufMaxLen - sizeof(MI_ISP_IQ_ApiBinFile_t))
        s32Ret = -1;
    else
        s32Ret = MI_ISP_IQ_ApiCmdLoadBinFile(DevId, Channel, binDataBuf, user_key);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("******************** Load api bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
    else
        CamOsPrintf("******************** Load api bin Success - %s ********************\n", filepath);
    CamOsMemRelease(binDataBuf);

    return s32Ret;
}

MI_S32 MI_ISP_ApiCmdLoadCaliData(MI_U32 DevId, MI_U32 Channel, MI_ISP_IQ_CaliItem_e eCaliItem, char *filepath)
{
    MI_S32 s32Ret;
    MI_U32 binBufMaxLen;
    MI_U8 *binDataBuf;

    s32Ret = _MI_ISP_ReadFile(__FUNCTION__, filepath, " ", &binDataBuf, &binBufMaxLen);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    s32Ret = MI_ISP_IQ_ApiCmdLoadCaliData(DevId, Channel, binDataBuf, binBufMaxLen, eCaliItem);
    if (s32Ret != MI_SUCCESS)
        CamOsPrintf("******************** Load calibration bin Fail - ERROR CODE (0x%x) ********************\n", s32Ret);
    else
        CamOsPrintf("******************** Load calibration bin Success - %s  ********************\n", filepath);
    CamOsMemRelease(binDataBuf);

    return s32Ret;
}

MI_S32 MI_ISP_SetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 ApiLen, MI_U8 *pApiBuf)
{
    const MI_ISP_ApiEntry_t *pstEntry = MI_ISP_FIND_API(g_astCus3aSetTbl, ApiId);

    if (!pstEntry)
        return MI_ISP_IQ_SetAll(DevId, Channel, ApiId, ApiLen, pApiBuf);
    if (ApiLen != pstEntry->u32Len)
    {
        CamOsPrintf("[%s][%s] APIID:%d error param \n", MI_ISP_FILE_NAME, __FUNCTION__, ApiId);
        return -1;
    }

    return pstEntry->fpFunc(DevId, Channel, pApiBuf);
}

MI_S32 MI_ISP_GetAll(MI_U32 DevId, MI_U32 Channel, MI_U16 ApiId, MI_U32 *ApiLen, MI_U8 *pApiBuf)
{
    const MI_ISP_ApiEntry_t *pstEntry = MI_ISP_FIND_API(g_astCus3aGetTbl, ApiId);

    if (!pstEntry)
        return MI_ISP_IQ_GetAll(DevId, Channel, ApiId, ApiLen, pApiBuf);
    *ApiLen = pstEntry->u32Len;

    return pstEntry->fpFunc(DevId, Channel, pApiBuf);
}
