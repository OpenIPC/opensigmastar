#include "../../../common/hal_common/mhal_common.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../isplog.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../../../../interface/include/isp/mhal_vpe_isp.h"
#include "../libcamera.h"
#include "../libcamera_iq_struct.h"
#include "../libcamera_io.h"
#include "../ifado/ifado_reg_isp0.h"
#include "../ifado/ifado_reg_isp1.h"
#include "../ifado/ifado_reg_isp2.h"
#include "../ifado/ifado_reg_isp_af1.h"
#include "../ifado/ifado_reg_isp_af.h"
#include "../ifado/ifado_reg_isp_alsc.h"
#include "../ifado/ifado_reg_isp_ci.h"
#include "../ifado/ifado_reg_isp_ct_spk.h"
#include "../ifado/ifado_reg_isp_decomp.h"
#include "../ifado/ifado_reg_isp_dnr00.h"
#include "../ifado/ifado_reg_isp_dnr01.h"
#include "../ifado/ifado_reg_isp_dnr02.h"
#include "../ifado/ifado_reg_isp_dnr03.h"
#include "../ifado/ifado_reg_isp_dnr04.h"
#include "../ifado/ifado_reg_isp_dnr05.h"
#include "../ifado/ifado_reg_isp_dnr06.h"
#include "../ifado/ifado_reg_isp_dnr07.h"
#include "../ifado/ifado_reg_isp_dobc.h"
#include "../ifado/ifado_reg_isp_dpc.h"
#include "../ifado/ifado_reg_isp_ee.h"
#include "../ifado/ifado_reg_isp_fbcd.h"
#include "../ifado/ifado_reg_isp_gain1.h"
#include "../ifado/ifado_reg_isp_hdr1.h"
#include "../ifado/ifado_reg_isp_hdr.h"
#include "../ifado/ifado_reg_isp_tnr.h"
#include "../ifado/ifado_reg_isp_log.h"
#include "../ifado/ifado_reg_isp_lsc.h"
#include "../ifado/ifado_reg_isp_mlnr0.h"
#include "../ifado/ifado_reg_isp_mlnr1.h"
#include "../ifado/ifado_reg_isp_mload.h"
#include "../ifado/ifado_reg_isp_patgen.h"
#include "../ifado/ifado_reg_isp_pxl0.h"
#include "../ifado/ifado_reg_isp_pxl1.h"
#include "../ifado/ifado_reg_isp_rgbir.h"
#include "../ifado/ifado_reg_isp_rot.h"
#include "../ifado/ifado_reg_isp_shp0.h"
#include "../ifado/ifado_reg_isp_sta.h"
#include "../ifado/ifado_reg_isp_tnr_log.h"
#include "../ifado/ifado_reg_isp_wdr0.h"
#include "../ifado/ifado_reg_isp_wdr1.h"
#include "../ifado/ifado_reg_isp_wdr2.h"
#include "../ifado/ifado_reg_isp_wdr3.h"
#include "../ifado/ifado_reg_isp_wdr4.h"
#include "../ifado/ifado_reg_isp_wdr5.h"
#include "../ifado/ifado_reg_isp_wdr6.h"
#include "../ifado/ifado_reg_isp_xnr.h"
#include "../ifado/ifado_reg_isp_xvr2.h"
#include "../ifado/ifado_reg_isp_xvr.h"
#include "../ifado/ifado_reg_isp_yee0.h"
#include "../ifado/ifado_reg_isp_yee10.h"
#include "../ifado/ifado_reg_isp_yee11.h"
#include "../ifado/ifado_reg_isp_yee12.h"
#include "../ifado/ifado_reg_isp_yee1.h"
#include "../ifado/ifado_reg_isp_yee2.h"
#include "../ifado/ifado_reg_isp_yuv0.h"
#include "../ifado/hal_isp_af.h"
#include "../drv_ms_isp_general.h"
#include "../ifado/hal_isp.h"
#include "../ifado/hal_isp_shadow.h"
#include "../ifado/hal_mload.h"
#include "../mdrv_mload.h"
#include "../drv_isp_shadow.h"
#include "../drv_isp.h"
#include "../ifado/dbg_id.h"
#include "../drv_ms_rwcfg.h"
#include "../ifado/iq_apiset.h"
#include "../isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../../../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../../../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../../../interface/include/sensor/mi_sensor_internal.h"
#include "../isp_utility.h"
#include "../../../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../../../vif/drv/pub/drv_vif_internal.h"
#include "../../../../interface/include/vif/mi_vif_internal.h"
#include "../libcamera_private.h"
#include "../ifado/iq_struct.h"
#include "../ifado/iq_regset.h"
#include "../drv_cam_autowhitebalance_simple.h"
#include "mi_isp_api_id.h"

#define MS_CAM_SUCCESS (0)
#define MS_CAM_ERR_NOT_SUPPORT ((s32)0xA0212201)
#define MS_CAM_ERR_FAIL ((s32)0xA0212202)
#define MS_CAM_ERR_INVALID_PARAM ((s32)0xA0212203)
#define MS_CAM_ERR_NULL_PTR ((s32)0xA0212206)
#define MS_CAM_ERR_SIZE_MISMATCH ((s32)0xA0212208)
#define MS_CAM_ERR_UNKNOWN_ID ((s32)0xA0212209)

#define ISP_ROOT_LEN 64
#define ISP_API_SIZE_MSG "Structure size not match (correct,input) = "
#define ISP_API_CASE(id, name, type, call)                                                              \
    case id:                                                                                            \
        if (nSize != sizeof(type))                                                                      \
        {                                                                                               \
            ISPMID_ERR("[ERROR - " name "] %s(%5d,%5d)\n", ISP_API_SIZE_MSG, sizeof(type), nSize);      \
            ret = MS_CAM_ERR_SIZE_MISMATCH;                                                             \
        }                                                                                               \
        else                                                                                            \
            ret = call;                                                                                 \
        break;


s32 LIBCAMERA_IO_CamIspSetRotate(u32 nChannel, MS_CAM_ROTATIONTYPE *RotateType);
s32 LIBCAMERA_IO_CamIspGetIspRoot(u32 nChannel, char *pIspRoot, u32 u32MaxStrLen);
s32 LIBCAMERA_IO_CamIspGetAeHwAvgStats(u32 nDevId, u32 nChannel, ISP_AE_HW_STATISTICS_t *pStats);
s32 LIBCAMERA_IO_CamIspGetAwbHwAvgStats(u32 nDevId, u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
s32 LIBCAMERA_IO_CamIspGetAwbHwAvgStatsShort(u32 nDevId, u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
s32 LIBCAMERA_IO_CamIspGetHistoHwStats(u32 nDevId, u32 nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, u32 nHistoSel);
s32 LIBCAMERA_IO_CamIspGetRgbIrHistoHwStats(u32 nDevId, u32 nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats);
s32 LIBCAMERA_IO_CamIspGetVipHistoHwStats(u32 nDevId, u32 nChannel, ISP_VIP_HISTO_HW_STATISTICS_t *pStats);
s32 LIBCAMERA_IO_CamIspGetAeInitStatus(u32 nDevId, u32 nChannel, CusAeInitParam_t *pStatus);
s32 LIBCAMERA_IO_CamIspGetAeStatus(u32 nDevId, u32 nChannel, CusAEInfo_t *pStatus);
s32 LIBCAMERA_IO_CamIspSetAeParam(u32 nDevId, u32 nChannel, CusAEResult_t *pParam);
s32 LIBCAMERA_IO_CamIspGetAwbStatus(u32 nDevId, u32 nChannel, CusAWBInfo_t *pStatus);
s32 LIBCAMERA_IO_CamIspSetAwbParam(u32 nDevId, u32 nChannel, CusAWBResult_t *pParam);
s32 LIBCAMERA_IO_CamIspGetAfStatus(u32 nDevId, u32 nChannel, CusAFInfo_t *pStatus);
s32 LIBCAMERA_IO_CamIspSetAfParam(u32 nDevId, u32 nChannel, CusAfResult_t *pParam);
s32 LIBCAMERA_IO_CamIspGetInputSize(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pSize);
s32 LIBCAMERA_IO_CamIspSetInject3aEnable(u32 nDevId, u32 nChannel, CusInject3AEnable_t *pParam);
s32 LIBCAMERA_IO_CamIspSetCus3aEnable(u32 nDevId, u32 nChannel, Cus3AEnable_t *pParam);
s32 LIBCAMERA_IO_CamIspGetFrameMetaInfo(u32 nDevId, u32 nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus);
s32 LIBCAMERA_IO_CamIspReadSensorData(u32 nDevId, u32 nChannel, CusSensorI2cParam_t *pParam);
s32 LIBCAMERA_IO_CamIspWriteSensorData(u32 nDevId, u32 nChannel, CusSensorI2cParam_t *pParam);
s32 MS_CAM_ISP_SetEarlyAwbDone(u32 nDevId, u32 nChannel, MS_CAM_EARLY_AWB_DONE_T *ptCamEarlyAwbDone);
s32 MS_CAM_ISP_SetAeStatsPostProcessing(u32 nDevId, u32 nChannel, MS_CAM_AE_STATS_POST_PROCESSING_e AeStatsPostProcessing);
s32 MS_CAM_ISP_SetAwbStatsPostProcessing(u32 nDevId, u32 nChannel, MS_CAM_AWB_STATS_POST_PROCESSING_e AwbStatsPostProcessing);
s32 LIBCAMERA_IO_CamIspSetAwbWindowBlockRange(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize);
s32 LIBCAMERA_IO_CamIspSetAeWindowBlockNumber(u32 nDevId, u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM eBlkNum);
s32 LIBCAMERA_IO_CamIspGetAeWindowBlockNumber(u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM *eBlkNum);
s32 LIBCAMERA_IO_CamIspSetAeWindowBlockRange(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize);
s32 LIBCAMERA_IO_CamIspSetHistogramWindow(u32 nDevId, u32 nChannel, const MS_CAM_AE_HIST_WIN *HistWin);
s32 LIBCAMERA_IO_CamIspGetHistogramWindow(u32 nDevId, u32 nChannel, MS_CAM_AE_HIST_WIN *HistWin);
s32 LIBCAMERA_IO_CamIspSetAwbSampling(u32 nDevId, u32 nChannel, const MS_AWB_Sample_t *data);
s32 LIBCAMERA_IO_CamIspGetAwbSampling(u32 nDevId, u32 nChannel, MS_AWB_Sample_t *data);
s32 LIBCAMERA_IO_CamIspGetAfHwStats(u32 nDevId, u32 nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo);
s32 LIBCAMERA_IO_CamIspSetAfWindow(u32 nDevId, u32 nChannel, MS_CAM_AF_WINDOW_TYPE_t *data);
s32 LIBCAMERA_IO_CamIspGetAfWindow(u32 nDevId, u32 nChannel, MS_CAM_AF_WINDOW_TYPE_t *data);
s32 LIBCAMERA_IO_CamIspGetAfWinPixelCount(u32 nDevId, u32 nChannel, MS_CAM_AF_WIN_PX_CNT_TYPE_t *data);
s32 LIBCAMERA_IO_CamIspSetAfFilter(u32 nDevId, u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr);
s32 LIBCAMERA_IO_CamIspGetAfFilter(u32 nDevId, u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr);
s32 LIBCAMERA_IO_CamIspSetAfYParam(u32 nDevId, u32 nChannel, MS_CAM_AF_YPARAM *data);
s32 LIBCAMERA_IO_CamIspGetAfYParam(u32 nDevId, u32 nChannel, MS_CAM_AF_YPARAM *data);
s32 LIBCAMERA_IO_CamIspSetAfSource(u32 nDevId, u32 nChannel, MS_CAM_AF_SOURCE_e *data);
s32 LIBCAMERA_IO_CamIspGetAfSource(u32 nDevId, u32 nChannel, MS_CAM_AF_SOURCE_e *data);
s32 LIBCAMERA_IO_CamIspSetAeSource(u32 nDevId, u32 nChannel, MS_CAM_AE_SOURCE_e *data);
s32 LIBCAMERA_IO_CamIspGetAeSource(u32 nDevId, u32 nChannel, MS_CAM_AE_SOURCE_e *data);
s32 MS_CAM_SetHISTO_Source(u32 nDevId, u32 nChannel, MS_CAM_HISTO_SOURCE_e *data);
s32 MS_CAM_GetHISTO_Source(u32 nDevId, u32 nChannel, MS_CAM_HISTO_SOURCE_e *data);
s32 LIBCAMERA_IO_CamIspSetAwbSource(u32 nDevId, u32 nChannel, MS_CAM_AWB_SOURCE_Exposure_t *data);
s32 LIBCAMERA_IO_CamIspGetAwbSource(u32 nDevId, u32 nChannel, MS_CAM_AWB_SOURCE_Exposure_t *data);
s32 LIBCAMERA_IO_CamIspGetImageResolution(u32 nDevId, u32 nChannel, MS_CAM_IMAGE_RESOLUTION *data);
s32 LIBCAMERA_IO_CamIspEnableOutImage(u32 nDevId, u32 nChannel, MS_CAM_ISP_OUT_IMAGE *data);
s32 LIBCAMERA_IO_CamIspGetOutImageCount(u32 nDevId, u32 nChannel, MS_U32 *data);
s32 LIBCAMERA_IO_CamIspCaptureHdrRawImage(u32 nDevId, u32 nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage);
s32 LIBCAMERA_IO_CamIspCaptureRawImage(u32 nDevId, u32 nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage);
s32 LIBCAMERA_IO_CamIspSetAeOpMode(u32 nDevId, u32 nChannel, CusAeOpMode_e eAeOpMode);
s32 LIBCAMERA_IO_CamIspGetDoAeCount(u32 nDevId, u32 nChannel, MI_U32 *uDoAeCount);
s32 LIBCAMERA_IO_CamIspGetIqSize(u32 nDevId, u32 nChannel, MI_U32 *pu32IqSize);
s32 LIBCAMERA_IO_CamIspLoadIqData(u32 nDevId, u32 nChannel, MI_PTR pBuf);
s32 MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter);
s32 LIBCAMERA_IO_EarlyOpenIsValidCmd(u32 nCtlID);
s32 MS_CAM_IspApiSet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
s32 MS_CAM_IspApiGet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
void *DrvAlgoGetIqBinBufPtrByChannel(unsigned int uCh, unsigned int nIndex);
u16 DrvAlgoConvertIqFileIndex(u16 sensorId);

static IspCmdFilter_t g_stIspApiCmdFilter;

u16 DrvAlgoConvertIqFileIndex(u16 sensorId)
{
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetRotate(u32 nChannel, MS_CAM_ROTATIONTYPE *RotateType)
{

    ISPMID_ERR("[%s] - [ERROR] I5 API not support.\n", __FUNCTION__);
    return MS_CAM_ERR_NOT_SUPPORT;
}

s32 LIBCAMERA_IO_CamIspGetIspRoot(u32 nChannel, char *pIspRoot, u32 u32MaxStrLen)
{
    const char *pcVal;
    s32 sts32;
    s32 sts322;

    pcVal = LIBCAMERA_MODULE_GetIspRootPath();
    sts32 = CamOsSnprintf(pIspRoot, u32MaxStrLen, "%s", pcVal);
    sts322 = MS_CAM_ERR_FAIL;
    if (sts32 > -1)
    {
        sts322 = 0;
    }
    return sts322;
}

s32 LIBCAMERA_IO_CamIspGetAeHwAvgStats(u32 nDevId, u32 nChannel, ISP_AE_HW_STATISTICS_t *pStats)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetAeStats(nDevId, nChannel, 0, 0xb400, pStats->nAvg, &pStats->nBlkX, &pStats->nBlkY);
    sts32 = MS_CAM_ERR_NOT_SUPPORT;
    if (s32Val != 0)
    {
        sts32 = 0;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetAwbHwAvgStats(u32 nDevId, u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetAwbStats(nDevId, nChannel, 0, 0x8700, pStats->nAvg, &pStats->nBlkX, &pStats->nBlkY);
    sts32 = MS_CAM_ERR_NOT_SUPPORT;
    if (s32Val != 0)
    {
        sts32 = 0;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetAwbHwAvgStatsShort(u32 nDevId, u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetAwbStats(nDevId, nChannel, 1, 0x8700, pStats->nAvg, &pStats->nBlkX, &pStats->nBlkY);
    sts32 = MS_CAM_ERR_NOT_SUPPORT;
    if (s32Val != 0)
    {
        sts32 = 0;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetHistoHwStats(u32 nDevId, u32 nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, u32 nHistoSel)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetHistoStats(nDevId, nChannel, nHistoSel, 0x100, pStats->nHisto);
    sts32 = MS_CAM_ERR_NOT_SUPPORT;
    if (s32Val != 0)
    {
        sts32 = 0;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetRgbIrHistoHwStats(u32 nDevId, u32 nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetRgbIrHistoStats(nDevId, nChannel, 0x200, pStats->nHisto);
    sts32 = MS_CAM_ERR_NOT_SUPPORT;
    if (s32Val != 0)
    {
        sts32 = 0;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetVipHistoHwStats(u32 nDevId, u32 nChannel, ISP_VIP_HISTO_HW_STATISTICS_t *pStats)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetVipHistoStats(nDevId, nChannel, 0x200, pStats->nHisto);
    sts32 = MS_CAM_ERR_NOT_SUPPORT;
    if (s32Val != 0)
    {
        sts32 = 0;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetAeInitStatus(u32 nDevId, u32 nChannel, CusAeInitParam_t *pStatus)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetAeInitStatus(nDevId, nChannel, pStatus);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetAeStatus(u32 nDevId, u32 nChannel, CusAEInfo_t *pStatus)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetAeCurStatus(nDevId, nChannel, pStatus);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspSetAeParam(u32 nDevId, u32 nChannel, CusAEResult_t *pParam)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspSetAeParam(nDevId, nChannel, pParam);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetAwbStatus(u32 nDevId, u32 nChannel, CusAWBInfo_t *pStatus)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetAwbCurStatus(nDevId, nChannel, pStatus);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspSetAwbParam(u32 nDevId, u32 nChannel, CusAWBResult_t *pParam)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspSetAwbParam(nDevId, nChannel, (CusAwbOutput_t *)pParam);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetAfStatus(u32 nDevId, u32 nChannel, CusAFInfo_t *pStatus)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetAfCurStatus(nDevId, nChannel, pStatus);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspSetAfParam(u32 nDevId, u32 nChannel, CusAfResult_t *pParam)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspSetAfParam(nDevId, nChannel, pParam);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetInputSize(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pSize)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspGetInputSize(nDevId, nChannel, pSize);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspSetInject3aEnable(u32 nDevId, u32 nChannel, CusInject3AEnable_t *pParam)
{
    int s32Val;
    s32 sts32;

    s32Val = COMMON_ISP_EnableInject3aProcs(nDevId, nChannel, pParam);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = 5;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspSetCus3aEnable(u32 nDevId, u32 nChannel, Cus3AEnable_t *pParam)
{
    int s32Val;
    s32 sts32;

    s32Val = COMMON_ISP_EnableCus3A(nDevId, nChannel, pParam);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspGetFrameMetaInfo(u32 nDevId, u32 nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus)
{
    return 0;
}

s32 LIBCAMERA_IO_CamIspReadSensorData(u32 nDevId, u32 nChannel, CusSensorI2cParam_t *pParam)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspSensorI2cRead(nDevId, nChannel, pParam);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspWriteSensorData(u32 nDevId, u32 nChannel, CusSensorI2cParam_t *pParam)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspSensorI2cWrite(nDevId, nChannel, pParam);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 MS_CAM_ISP_SetAeStatsPostProcessing(u32 nDevId, u32 nChannel, MS_CAM_AE_STATS_POST_PROCESSING_e AeStatsPostProcessing)
{
    int s32Val;
    s32 sts32;

    s32Val = CameraSetAeStatsPostProcessing(nDevId, nChannel, AeStatsPostProcessing);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 MS_CAM_ISP_SetAwbStatsPostProcessing(u32 nDevId, u32 nChannel, MS_CAM_AWB_STATS_POST_PROCESSING_e AwbStatsPostProcessing)
{
    int s32Val;
    s32 sts32;

    s32Val = CameraSetAwbStatsPostProcessing(nDevId, nChannel, AwbStatsPostProcessing);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspSetAwbWindowBlockRange(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize)
{
    int s32Val;
    RECT_t stRECT;

    stRECT.x = (MS_U32)pstAeAwbCropSize->u2CropX;
    stRECT.y = (MS_U32)pstAeAwbCropSize->u2CropY;
    stRECT.w = (MS_U32)pstAeAwbCropSize->u2CropW;
    stRECT.h = (MS_U32)pstAeAwbCropSize->u2CropH;
    s32Val = LIBCAMERA_CameraIspSetAwbWinBlockRange(nDevId, nChannel, &stRECT);
    return s32Val;
}

s32 LIBCAMERA_IO_CamIspSetAeWindowBlockNumber(u32 nDevId, u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM eBlkNum)
{
    int s32Val;
    u32 u32Vals[15];

    u32Vals[0] = 0x10;
    u32Vals[1] = 0x18;
    u32Vals[2] = 0x20;
    u32Vals[3] = 0x18;
    u32Vals[4] = 0x40;
    u32Vals[5] = 0x30;
    u32Vals[6] = 0x40;
    u32Vals[7] = 0x2d;
    u32Vals[8] = 0x80;
    u32Vals[9] = 0x50;
    u32Vals[10] = 0x80;
    u32Vals[11] = 0x5a;
    u32Vals[12] = 0x20;
    u32Vals[13] = 0x20;
    if (MS_AE_32x32 < eBlkNum)
    {
        ISPMID_ERR("%s, ch:%u eBlkNum %d is over range.\n", __FUNCTION__, nChannel, eBlkNum);
        return -1;
    }
    s32Val = LIBCAMERA_CameraIspSetAeWinBlock(nDevId, nChannel, u32Vals[eBlkNum * 2], u32Vals[eBlkNum * 2 + 1]);
    return s32Val;
}

s32 LIBCAMERA_IO_CamIspGetAeWindowBlockNumber(u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM *eBlkNum)
{
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAeWindowBlockRange(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize)
{
    int s32Val;
    RECT_t stRECT;

    stRECT.x = (MS_U32)pstAeAwbCropSize->u2CropX;
    stRECT.y = (MS_U32)pstAeAwbCropSize->u2CropY;
    stRECT.w = (MS_U32)pstAeAwbCropSize->u2CropW;
    stRECT.h = (MS_U32)pstAeAwbCropSize->u2CropH;
    s32Val = LIBCAMERA_CameraIspSetAeWinBlockRange(nDevId, nChannel, &stRECT);
    return s32Val;
}

s32 LIBCAMERA_IO_CamIspSetHistogramWindow(u32 nDevId, u32 nChannel, const MS_CAM_AE_HIST_WIN *HistWin)
{
    LIBCAMERA_CameraIspSetHistoWins(nDevId, nChannel, HistWin);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetHistogramWindow(u32 nDevId, u32 nChannel, MS_CAM_AE_HIST_WIN *HistWin)
{
    LIBCAMERA_CameraIspGetHistoWins(nDevId, nChannel, HistWin);
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAwbSampling(u32 nDevId, u32 nChannel, const MS_AWB_Sample_t *data)
{
    LIBCAMERA_CameraIspSetAwbWinBlock(nDevId, nChannel, data->SizeX, data->SizeY, (u8)data->IncRatio);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetAwbSampling(u32 nDevId, u32 nChannel, MS_AWB_Sample_t *data)
{
    u8 u8Val;
    MI_U32 stU32;
    MI_U32 stU322;

    if (data != (MS_AWB_Sample_t *)0)
    {
        LIBCAMERA_CameraIspGetAwbWinBlock(nDevId, nChannel, &stU32, &stU322, &u8Val);
        data->SizeX = stU32;
        data->SizeY = stU322;
        data->IncRatio = (u32)u8Val;
    }
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetAfHwStats(u32 nDevId, u32 nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo)
{
    u32 row_num;
    u32 u32Val;

    row_num = 0;
    do
    {
        u32Val = row_num + 1;
        LIBCAMERA_CameraIspGetAfStats(nDevId, nChannel, 0x1c0, AFInfo->af_stats + row_num, row_num);
        row_num = u32Val;
    } while (u32Val != 0x10);
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAfWindow(u32 nDevId, u32 nChannel, MS_CAM_AF_WINDOW_TYPE_t *data)
{
    char *pcVal;
    u32 u32Val;
    u32 u32Val2;
    MS_CAM_AF_WINDOW_TYPE_t *pVal;
    u32 u32Val3;

    if ((u32)data->mode > MS_AF_ROI_MODE_MATRIX)
    {
        ISPMID_ERR("af win mode %u is unknown!!\n", data->mode);
        return MS_CAM_ERR_INVALID_PARAM;
    }
    if (data->mode == MS_AF_ROI_MODE_MATRIX && data->u32_vertical_block_number > ARRAY_SIZE(data->stParaAPI))
    {
        ISPMID_ERR("af win over range, %u rows!!\n", data->u32_vertical_block_number);
        return MS_CAM_ERR_INVALID_PARAM;
    }
    u32Val3 = 0;
    pVal = data;
    do
    {
        if (data->mode == MS_AF_ROI_MODE_MATRIX)
        {
            if ((u32Val3 < data->u32_vertical_block_number - 1) &&
                (pVal->stParaAPI[1].start_y <= pVal->stParaAPI[0].end_y))
            {
                u32Val3 = IspLogGetEn();
                if (!(u32Val3 & 2))
                {
                    return MS_CAM_ERR_INVALID_PARAM;
                }
                pcVal = "af win over range, next start_y <= end_y!!\n";
                goto next;
            }
            if ((u32Val3 < data->u32_vertical_block_number) &&
                (pVal->stParaAPI[0].end_y <= pVal->stParaAPI[0].start_y))
            {
                u32Val = IspLogGetEn();
                if (!(u32Val & 2))
                {
                    return MS_CAM_ERR_INVALID_PARAM;
                }
                pcVal = "id:%d, af win over range, end_y <= start_y!!\n";
                goto next2;
            }
        }
        else if (pVal->stParaAPI[0].end_y <= pVal->stParaAPI[0].start_y)
        {
            u32Val3 = IspLogGetEn();
            if (!(u32Val3 & 2))
            {
                return MS_CAM_ERR_INVALID_PARAM;
            }
            pcVal = "af win over range, end_y <= start_y!!\n";
        next:
            CamOsPrintf(pcVal);
            return MS_CAM_ERR_INVALID_PARAM;
        }
        u32Val2 = pVal->stParaAPI[0].end_x;
        u32Val = pVal->stParaAPI[0].start_x;
        if (u32Val2 <= u32Val)
        {
            u32Val = IspLogGetEn();
            if (!(u32Val & 2))
            {
                return MS_CAM_ERR_INVALID_PARAM;
            }
            pcVal = "id:%d, af win over range, end_x <= start_x!!\n";
        next2:
            CamOsPrintf(pcVal, u32Val3);
            return MS_CAM_ERR_INVALID_PARAM;
        }
        if ((((u32Val > 0x3ff) || (u32Val2 > 0x3ff)) || (pVal->stParaAPI[0].start_y > 0x3ff)) ||
            (pVal->stParaAPI[0].end_y > 0x3ff))
        {
            pVal->stParaAPI[0].end_y = 0x3ff;
            ISPMID_ERR("af win over range, end_y!!\n");
        }
        u32Val3++;
        pVal = (MS_CAM_AF_WINDOW_TYPE_t *)&pVal->stParaAPI[0].end_x;
        if (u32Val3 == 15)
        {
            LIBCAMERA_CameraIspSetAfRoiMode(nDevId, nChannel, data);
            LIBCAMERA_CameraIspSetAfWindow(nDevId, nChannel, data);
            return 0;
        }
    } while (true);
}

s32 LIBCAMERA_IO_CamIspGetAfWindow(u32 nDevId, u32 nChannel, MS_CAM_AF_WINDOW_TYPE_t *data)
{
    LIBCAMERA_CameraIspGetAfRoiMode(nDevId, nChannel, data);
    LIBCAMERA_CameraIspGetAfWindow(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetAfWinPixelCount(u32 nDevId, u32 nChannel, MS_CAM_AF_WIN_PX_CNT_TYPE_t *data)
{
    LIBCAMERA_CameraIspGetAfWinPixelCount(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAfFilter(u32 nDevId, u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr)
{
    LIBCAMERA_CameraIspSetAfFilterAttr(nDevId, nChannel, AFAttr);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetAfFilter(u32 nDevId, u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr)
{
    LIBCAMERA_CameraIspGetAfFilterAttr(nDevId, nChannel, AFAttr);
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAfYParam(u32 nDevId, u32 nChannel, MS_CAM_AF_YPARAM *data)
{
    LIBCAMERA_CameraIspSetAfYParam(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetAfYParam(u32 nDevId, u32 nChannel, MS_CAM_AF_YPARAM *data)
{
    LIBCAMERA_CameraIspGetAfYParam(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAfSource(u32 nDevId, u32 nChannel, MS_CAM_AF_SOURCE_e *data)
{
    LIBCAMERA_CameraIspSetAfSource(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetAfSource(u32 nDevId, u32 nChannel, MS_CAM_AF_SOURCE_e *data)
{
    LIBCAMERA_CameraIspGetAfSource(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAeSource(u32 nDevId, u32 nChannel, MS_CAM_AE_SOURCE_e *data)
{
    LIBCAMERA_CameraIspSetAeSource(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetAeSource(u32 nDevId, u32 nChannel, MS_CAM_AE_SOURCE_e *data)
{
    LIBCAMERA_CameraIspGetAeSource(nDevId, nChannel, data);
    return 0;
}

s32 MS_CAM_SetHISTO_Source(u32 nDevId, u32 nChannel, MS_CAM_HISTO_SOURCE_e *data)
{
    CameraSetHISTO_Source(nDevId, nChannel, data);
    return 0;
}

s32 MS_CAM_GetHISTO_Source(u32 nDevId, u32 nChannel, MS_CAM_HISTO_SOURCE_e *data)
{
    CameraGetHISTO_Source(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAwbSource(u32 nDevId, u32 nChannel, MS_CAM_AWB_SOURCE_Exposure_t *data)
{
    LIBCAMERA_CameraIspSetAwbSource(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetAwbSource(u32 nDevId, u32 nChannel, MS_CAM_AWB_SOURCE_Exposure_t *data)
{
    LIBCAMERA_CameraIspGetAwbSource(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetImageResolution(u32 nDevId, u32 nChannel, MS_CAM_IMAGE_RESOLUTION *data)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspImageStoreGetResolution(nDevId, nChannel, data->u32Node, &data->u32image_width, &data->u32image_height,
                                                        &data->u32PixelDepth);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 LIBCAMERA_IO_CamIspEnableOutImage(u32 nDevId, u32 nChannel, MS_CAM_ISP_OUT_IMAGE *data)
{
    LIBCAMERA_ImageStoreEnable(nDevId, nChannel, data);
    return 0;
}

s32 LIBCAMERA_IO_CamIspGetOutImageCount(u32 nDevId, u32 nChannel, MS_U32 *data)
{
    return LIBCAMERA_CameraIspImageStoreGetCounter(nDevId, nChannel, data);
}

s32 LIBCAMERA_IO_CamIspCaptureRawImage(u32 nDevId, u32 nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage)
{
    return 0;
}

s32 LIBCAMERA_IO_CamIspSetAeOpMode(u32 nDevId, u32 nChannel, CusAeOpMode_e eAeOpMode)
{
    int s32Val;
    s32 sts32;

    s32Val = LIBCAMERA_CameraIspSetAeOpMode(nDevId, nChannel, eAeOpMode);
    sts32 = 0;
    if (s32Val != 0)
    {
        sts32 = MS_CAM_ERR_NOT_SUPPORT;
    }
    return sts32;
}

s32 MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter)
{
    CamOsMemcpy(&g_stIspApiCmdFilter, pCmdFilter, 8);
    return 0;
}

s32 LIBCAMERA_IO_EarlyOpenIsValidCmd(u32 nCtlID)
{
    s32 sts32;
    u32 u32Val;
    u32 u32Val2;

    if (((nCtlID - 0x1000 < 0xc00) || (nCtlID - 0x2400 < 0xa00)) || (nCtlID - 0x2fff < 0x102))
    {
        return 0;
    }
    if (nCtlID - 0x2e00 < 0x200)
    {
        if (nCtlID < 0x2e19)
        {
            if (nCtlID > 0x2e03)
            {
                u32Val2 = nCtlID - 0x2e04;
                u32Val = 0x100015;
            next:
                if ((u32Val & 1 << (u32Val2 & 0xff)) == 0)
                {
                    sts32 = 5;
                }
                else
                {
                    sts32 = 0;
                }
                return sts32;
            }
        }
        else
        {
            u32Val2 = nCtlID - 0x2e20;
            if (u32Val2 < 0x1d)
            {
                u32Val = 0x1001a001;
                goto next;
            }
        }
    }
    return 5;
}

s32 MS_CAM_IspApiSet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    s32 ret = MS_CAM_SUCCESS;
    CommonIspChData_t *pIspChData;
    AeHandle hAe;
    AwbHandle hAwb;
    IqCfgHandle hIq;

    if (g_stIspApiCmdFilter.fpIspApiSet)
    {
        ret = g_stIspApiCmdFilter.fpIspApiSet(nChannel, nCtlID, nSize, pData);
        if (ret != MS_CAM_ERR_UNKNOWN_ID)
            return ret;
    }

    if (nCtlID == ID_API_CUS_3A_ENABLE)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize != sizeof(Cus3AEnable_t))
        {
            ISPMID_ERR("[ERROR - ISP API GET CUS_3A_ENABLE] %s(%5d,%5d)\n", ISP_API_SIZE_MSG, sizeof(Cus3AEnable_t), nSize);
            ret = MS_CAM_ERR_SIZE_MISMATCH;
        }
        else
            ret = LIBCAMERA_IO_CamIspSetCus3aEnable(nDevId, nChannel, pData);
        goto out;
    }
    if (nCtlID == ID_API_CUS_INJECT3A_ENABLE)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize != sizeof(CusInject3AEnable_t))
        {
            ISPMID_ERR("[ERROR - ISP AP SET CUS INJECT3A ENABLE] %s(%5d,%5d)\n", ISP_API_SIZE_MSG, sizeof(CusInject3AEnable_t), nSize);
            ret = 14;
        }
        else
            ret = LIBCAMERA_IO_CamIspSetInject3aEnable(nDevId, nChannel, pData);
        goto out;
    }

    CameraOS_MutexLock(nDevId);
    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nChannel];
    if (pIspChData == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        ret = MS_CAM_ERR_FAIL;
        goto out;
    }

    hAe = pIspChData->tAe.hAe;
    hAwb = pIspChData->tAwb.hAwb;
    hIq = pIspChData->tIq[pIspChData->_uIspIqActIndex].hIq;
    if (nCtlID >= ID_API_ISP_AE_BASE && nCtlID <= ID_API_ISP_AE_END && hAe == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] AE handle have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        ret = MS_CAM_ERR_FAIL;
        goto out;
    }
    if (nCtlID >= ID_API_ISP_AWB_BASE && nCtlID <= ID_API_ISP_AWB_END && hAwb == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] AWB handle have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        ret = MS_CAM_ERR_FAIL;
        goto out;
    }
    if (hIq == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] IQ handle have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        ret = MS_CAM_ERR_FAIL;
        goto out;
    }
    if (pIspChData->_bIspChnEn == 0 && LIBCAMERA_IO_EarlyOpenIsValidCmd(nCtlID))
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] Cmd ID(%d) is invalid in early CameraOpen\n", __FUNCTION__, nDevId, nChannel, nCtlID);
        ret = MS_CAM_ERR_NOT_SUPPORT;
        goto out;
    }

    if ((nCtlID >= ID_API_ISP_IQ_BASE && nCtlID <= ID_API_ISP_AF_END) || (nCtlID >= ID_API_CALIBRATION_20_BASE && nCtlID <= ID_API_PLUGIN_END))
    {
        ret = DrvAlgo_IQ_IF_ApiSet(nCtlID, hAe, hAwb, NULL, hIq, nSize, pData);
        goto out;
    }

    switch (nCtlID)
    {
        ISP_API_CASE(ID_API_CUS_AE_SET_PARAM, "ISP API GET CUS_AE_SET_PARAM", CusAEResult_t, LIBCAMERA_IO_CamIspSetAeParam(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AWB_SET_PARAM, "ISP API GET CUS_AWB_SET_PARAM", CusAWBResult_t, LIBCAMERA_IO_CamIspSetAwbParam(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_WINDOW_BLOCK_NUMBER, "ISP API SET AE_WINDOW_BLOCK_NUMBER", MS_CAM_AE_WIN_BLOCK_NUM, LIBCAMERA_IO_CamIspSetAeWindowBlockNumber(nDevId, nChannel, *(MS_CAM_AE_WIN_BLOCK_NUM *)pData))
        ISP_API_CASE(ID_API_CUS_AWB_SAMPLING, "ISP API SET AWB_SAMPLING", MS_AWB_Sample_t, LIBCAMERA_IO_CamIspSetAwbSampling(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_WINDOW, "ISP API SET AF_WINDOW", MS_CAM_AF_WINDOW_TYPE_t, LIBCAMERA_IO_CamIspSetAfWindow(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_FILTER, "ISP API SET AF_FILTER", IspAfFilterAttr_t, LIBCAMERA_IO_CamIspSetAfFilter(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_FILTER_SQUARE, "ISP API SET AF_FILTER_SQ", IspAfFilterSq_t, LIBCAMERA_CameraIspSetAfFilterSq(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_HISTOGRAM_WINDOW, "ISP API SET AE_HISTOGRAM_WINDOW", MS_CAM_AE_HIST_WIN, LIBCAMERA_IO_CamIspSetHistogramWindow(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_I2C_ACCESS, "ISP API ID_API_CUS_I2C_ACCESS", CusSensorI2cParam_t, LIBCAMERA_IO_CamIspWriteSensorData(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_SET_PARAM, "ISP API ID_API_CUS_AF_SET_PARAM", CusAfResult_t, LIBCAMERA_IO_CamIspSetAfParam(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_CROP_SIZE, "ISP API SET AE_CROP_SIZE", MS_CAM_AE_AWB_CROP_SIZE, LIBCAMERA_IO_CamIspSetAeWindowBlockRange(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AWB_CROP_SIZE, "ISP API SET AWB_CROP_SIZE", MS_CAM_AE_AWB_CROP_SIZE, LIBCAMERA_IO_CamIspSetAwbWindowBlockRange(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_YPARAM, "ISP API SET AF_YPARAM", MS_CAM_AF_YPARAM, LIBCAMERA_IO_CamIspSetAfYParam(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_SOURCE, "ISP API SET AF_SOURCE", MS_CAM_AF_SOURCE_e, LIBCAMERA_IO_CamIspSetAfSource(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_PRE_FILTER, "ISP API SET IspAfPreFilter_t", IspAfPreFilter_t, LIBCAMERA_CameraIspSetAfPreFilter(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_YMAP, "ISP API SET IspAfYMap_t", IspAfYMap_t, LIBCAMERA_CameraIspSetAfYMap(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_LDG, "ISP API SET IspAfLdg_t", IspAfLdg_t, LIBCAMERA_CameraIspSetAfLdg(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_BNR, "ISP API SET IspAfBnr_t", IspAfBnr_t, LIBCAMERA_CameraIspSetAfBNR(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_PEAK_MODE, "ISP API SET IspAfPeakMode_t", IspAfPeakMode_t, LIBCAMERA_CameraIspSetAfPeakMode(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_STATS_POST_PROCESSING, "ISP API SET AE STATS POST PROCESSING", MS_CAM_AE_STATS_POST_PROCESSING_e, MS_CAM_ISP_SetAeStatsPostProcessing(nDevId, nChannel, *(MS_CAM_AE_STATS_POST_PROCESSING_e *)pData))
        ISP_API_CASE(ID_API_CUS_AWB_STATS_POST_PROCESSING, "ISP API SET AWB STATS POST PROCESSING", MS_CAM_AWB_STATS_POST_PROCESSING_e, MS_CAM_ISP_SetAwbStatsPostProcessing(nDevId, nChannel, *(MS_CAM_AWB_STATS_POST_PROCESSING_e *)pData))
        ISP_API_CASE(ID_API_CUS_AF_G_MODE, "ISP API SET IspAfGMode_t", IspAfGMode_t, LIBCAMERA_CameraIspSetAfGMode(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_FIR_FILTER, "ISP API SET IspAfFirFilter_t", IspAfFirFilter_t, LIBCAMERA_CameraIspSetAfFirFilter(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_SOURCE, "ISP API SET AE_SOURCE", MS_CAM_AE_SOURCE_e, LIBCAMERA_IO_CamIspSetAeSource(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AWB_SOURCE, "ISP API SET AWB_SOURCE", MS_CAM_AWB_SOURCE_Exposure_t, LIBCAMERA_IO_CamIspSetAwbSource(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_HISTO_SOURCE, "ISP API SET HISTO_SOURCE", MS_CAM_HISTO_SOURCE_e, MS_CAM_SetHISTO_Source(nDevId, nChannel, pData))
        case ID_API_CUS_AE_OP_MODE:
            if (nSize != sizeof(CusAeOpMode_e))
            {
                ISPMID_ERR("[Err] %d Size not match (correct,input) = (%5d,%5d)\n", nCtlID, sizeof(CusAeOpMode_e), nSize);
                ret = MS_CAM_ERR_SIZE_MISMATCH;
            }
            else
                ret = LIBCAMERA_IO_CamIspSetAeOpMode(nDevId, nChannel, *(CusAeOpMode_e *)pData);
            break;
        case ID_API_ISP_DeBugLevel_AE:
            pIspChData->tAe.tAeDbg.AE_DEBUG_LEVEL = *(MS_S32 *)pData;
            break;
        case ID_API_ISP_DeBugLevel_AWB:
            pIspChData->tAwb.tAwbDbg.AWB_DEBUG_LEVEL = *(MS_S32 *)pData;
            break;
        case ID_API_ISP_DeBugLevel_AWB_PERIOD:
            pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwbPerFrame = *(u32 *)pData;
            if (pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwbPerFrame > 100)
                pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwbPerFrame = 100;
            break;
        case ID_API_ISP_DeBugLevel_AF:
            pIspChData->tAf.tAfDbg.AF_DEBUG_LEVEL = *(MS_S32 *)pData;
            break;
        default:
            ISPMID_ERR("[%s]:%d [ERROR - ISP API SET] Not support - Ctrl ID = %d\n", __FUNCTION__, 0x6eb, nCtlID);
            ret = MS_CAM_ERR_UNKNOWN_ID;
            break;
    }

out:
    CameraOS_MutexUnlock(nDevId);
    return ret;
}

s32 MS_CAM_IspApiGet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    s32 ret = MS_CAM_SUCCESS;
    CommonIspChData_t *pIspChData;
    AeHandle hAe;
    AwbHandle hAwb;
    IqCfgHandle hIq;

    if (g_stIspApiCmdFilter.fpIspApiGet)
    {
        ret = g_stIspApiCmdFilter.fpIspApiGet(nChannel, nCtlID, nSize, pData);
        if (ret != MS_CAM_ERR_UNKNOWN_ID)
            return ret;
    }

    if (nCtlID == ID_API_COMMON_ISPROOT)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize != ISP_ROOT_LEN)
        {
            ISPMID_ERR("[ERROR - ISP API ID_API_COMMON_ISPROOT] %s(%5d,%5d)\n", ISP_API_SIZE_MSG, ISP_ROOT_LEN, nSize);
            ret = MS_CAM_ERR_SIZE_MISMATCH;
        }
        else
            ret = LIBCAMERA_IO_CamIspGetIspRoot(nChannel, pData, ISP_ROOT_LEN);
        goto out;
    }

    CameraOS_MutexLock(nDevId);
    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nChannel];
    if (pIspChData == NULL)
    {
        if (nCtlID != ID_API_ISP_IQ_PARAM_INIT_STATUS)
            ISPMID_ERR("[%s][ERROR - ISP [%d] channel [%d] have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        ret = MS_CAM_ERR_FAIL;
        goto out;
    }

    hAe = pIspChData->tAe.hAe;
    hAwb = pIspChData->tAwb.hAwb;
    hIq = pIspChData->tIq[pIspChData->_uIspIqActIndex].hIq;
    if (nCtlID >= ID_API_ISP_AE_BASE && nCtlID <= ID_API_ISP_AE_END && hAe == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] AE handle have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        ret = MS_CAM_ERR_FAIL;
        goto out;
    }
    if (nCtlID >= ID_API_ISP_AWB_BASE && nCtlID <= ID_API_ISP_AWB_END && hAwb == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] AWB handle have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        ret = MS_CAM_ERR_FAIL;
        goto out;
    }
    if (hIq == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] IQ handle have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        ret = MS_CAM_ERR_FAIL;
        goto out;
    }
    if (pIspChData->_bIspChnEn == 0 && LIBCAMERA_IO_EarlyOpenIsValidCmd(nCtlID))
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] Cmd ID(%d) is invalid in early CameraOpen\n", __FUNCTION__, nDevId, nChannel, nCtlID);
        ret = MS_CAM_ERR_NOT_SUPPORT;
        goto out;
    }

    if ((nCtlID >= ID_API_ISP_IQ_BASE && nCtlID <= ID_API_ISP_AF_END) || (nCtlID >= ID_API_CALIBRATION_20_BASE && nCtlID <= ID_API_PLUGIN_END))
    {
        DrvAlgo_IQ_IF_ApiGet(nCtlID, hAe, hAwb, NULL, hIq, nSize, pData);
        ret = MS_CAM_SUCCESS;
        goto out;
    }

    switch (nCtlID)
    {
        ISP_API_CASE(ID_API_CUS_AE_HW_AVG_STATS, "ISP API GET AE_HW_AVG_STATS", ISP_AE_HW_STATISTICS_t, LIBCAMERA_IO_CamIspGetAeHwAvgStats(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_HW_HISTO_0_STATS, "ISP API GET AE_HW_HISTO_0_STATS", ISP_HISTO_HW_STATISTICS_t, LIBCAMERA_IO_CamIspGetHistoHwStats(nDevId, nChannel, pData, 0))
        ISP_API_CASE(ID_API_CUS_AE_HW_HISTO_1_STATS, "ISP API GET AE_HW_HISTO_1_STATS", ISP_HISTO_HW_STATISTICS_t, LIBCAMERA_IO_CamIspGetHistoHwStats(nDevId, nChannel, pData, 1))
        ISP_API_CASE(ID_API_CUS_AE_GET_INIT_STATUS, "ISP API GET ID_API_CUS_AE_GET_INIT_STATUS", CusAeInitParam_t, LIBCAMERA_IO_CamIspGetAeInitStatus(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_GET_CUR_STATUS, "ISP API GET CUS_AE_GET_CUR_STATUS", CusAEInfo_t, LIBCAMERA_IO_CamIspGetAeStatus(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AWB_HW_AVG_STATS, "ISP API GET AWB_HW_AVG_STATS", ISP_AWB_HW_STATISTICS_t, LIBCAMERA_IO_CamIspGetAwbHwAvgStats(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AWB_GET_CUR_STATUS, "ISP API GET CUS_AWB_GET_CUR_STATUS", CusAWBInfo_t, LIBCAMERA_IO_CamIspGetAwbStatus(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_WINDOW_BLOCK_NUMBER, "ISP API GET AE_WINDOW_BLOCK_NUMBER", MS_CAM_AE_WIN_BLOCK_NUM, LIBCAMERA_IO_CamIspGetAeWindowBlockNumber(nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AWB_SAMPLING, "ISP API GET AWB_SAMPLING", MS_AWB_Sample_t, LIBCAMERA_IO_CamIspGetAwbSampling(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_STATS, "ISP API GET AF_QUERY_FOCUS_INFO", ISP_AF_HW_STATSISTICS_t, LIBCAMERA_IO_CamIspGetAfHwStats(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_WINDOW, "ISP API GET AF_WINDOW", MS_CAM_AF_WINDOW_TYPE_t, LIBCAMERA_IO_CamIspGetAfWindow(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_FILTER, "ISP API GET AF_FILTER", IspAfFilterAttr_t, LIBCAMERA_IO_CamIspGetAfFilter(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_FILTER_SQUARE, "ISP API GET AF_FILTER_SQ", IspAfFilterSq_t, LIBCAMERA_CameraIspGetAfFilterSq(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_HISTOGRAM_WINDOW, "ISP API GET AE_HISTOGRAM_WINDOW", MS_CAM_AE_HIST_WIN, LIBCAMERA_IO_CamIspGetHistogramWindow(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_GET_IMAGE_RESOLUTION, "ISP API GET IMAGE_RESOLUTION", MS_CAM_IMAGE_RESOLUTION, LIBCAMERA_IO_CamIspGetImageResolution(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_ENABLE_ISP_OUT_IMAGE, "ISP API GET ISP_OUT", MS_CAM_ISP_OUT_IMAGE, LIBCAMERA_IO_CamIspEnableOutImage(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT, "ISP API GET ISP_OUT_IMAGE_COUNT", MS_U32, LIBCAMERA_IO_CamIspGetOutImageCount(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_FRAME_META_INFO, "ISP API ID_API_CUS_FRAME_META_INFO", MS_CAM_ISP_FRAME_META_INFO_T, LIBCAMERA_IO_CamIspGetFrameMetaInfo(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_I2C_ACCESS, "ISP API ID_API_CUS_I2C_ACCESS", CusSensorI2cParam_t, LIBCAMERA_IO_CamIspReadSensorData(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AWB_HW_AVG_STATS_SHORT, "ISP API GET AWB_HW_AVG_STATS", ISP_AWB_HW_STATISTICS_t, LIBCAMERA_IO_CamIspGetAwbHwAvgStatsShort(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_CAPTURE_RAW_IMAGE, "ISP API GET CAPTURE_RAW_IMAGE", MS_CAM_CAPTURE_RAW_IMAGE, LIBCAMERA_IO_CamIspCaptureRawImage(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_HW_RGBIR_HISTO_STATS, "ISP API GET AE_HW_RGBIR_HISTO_STATS", ISP_RGBIR_HISTO_HW_STATISTICS_t, LIBCAMERA_IO_CamIspGetRgbIrHistoHwStats(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_GET_CUR_STATUS, "ISP API ID_API_CUS_AF_GET_CUR_STATIS", CusAFInfo_t, LIBCAMERA_IO_CamIspGetAfStatus(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_CROP_SIZE, "ISP API GET AE_CROP_SIZE", MS_CAM_AE_AWB_CROP_SIZE, MS_CAM_SUCCESS)
        ISP_API_CASE(ID_API_CUS_AWB_CROP_SIZE, "ISP API GET AWB_CROP_SIZE", MS_CAM_AE_AWB_CROP_SIZE, MS_CAM_SUCCESS)
        ISP_API_CASE(ID_API_CUS_AF_YPARAM, "ISP API GET AF_YPARAM", MS_CAM_AF_YPARAM, LIBCAMERA_IO_CamIspGetAfYParam(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_SOURCE, "ISP API GET AF_SOURCE", MS_CAM_AF_SOURCE_e, LIBCAMERA_IO_CamIspGetAfSource(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_PRE_FILTER, "ISP API GET IspAfPreFilter_t", IspAfPreFilter_t, LIBCAMERA_CameraIspGetAfPreFilter(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_YMAP, "ISP API GET IspAfYMap_t", IspAfYMap_t, LIBCAMERA_CameraIspGetAfYMap(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_LDG, "ISP API GET IspAfLdg_t", IspAfLdg_t, LIBCAMERA_CameraIspGetAfLdg(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_BNR, "ISP API GET IspAfBnr_t", IspAfBnr_t, LIBCAMERA_CameraIspGetAfBNR(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_PEAK_MODE, "ISP API GET IspAfPeakMode_t", IspAfPeakMode_t, LIBCAMERA_CameraIspGetAfPeakMode(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_HW_SHORT_HISTO_0_STATS, "ISP API GET AE_HW_SHORT_HISTO_0_STATS", ISP_HISTO_HW_STATISTICS_t, LIBCAMERA_IO_CamIspGetHistoHwStats(nDevId, nChannel, pData, 2))
        ISP_API_CASE(ID_API_CUS_AE_HW_SHORT_HISTO_1_STATS, "ISP API GET AE_HW_SHORT_HISTO_1_STATS", ISP_HISTO_HW_STATISTICS_t, MS_CAM_SUCCESS)
        ISP_API_CASE(ID_API_CUS_AE_HW_YUV_HISTO_STATS, "ISP API GET AE_HW_VIP_HISTO_STATS", ISP_VIP_HISTO_HW_STATISTICS_t, LIBCAMERA_IO_CamIspGetVipHistoHwStats(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_WINDOW_PIEXL_COUNT, "ISP API GET AF_WINDOW PIXEL COUNT", MS_CAM_AF_WIN_PX_CNT_TYPE_t, LIBCAMERA_IO_CamIspGetAfWinPixelCount(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_G_MODE, "ISP API GET IspAfGMode_t", IspAfGMode_t, LIBCAMERA_CameraIspGetAfGMode(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AF_FIR_FILTER, "ISP API GET IspAfFirFilter_t", IspAfFirFilter_t, LIBCAMERA_CameraIspGetAfFirFilter(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_GET_INPUT_SIZE, "ISP API GET INPUT_SIZE", MS_CAM_AE_AWB_CROP_SIZE, LIBCAMERA_IO_CamIspGetInputSize(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AE_SOURCE, "ISP API GET AE_SOURCE", MS_CAM_AE_SOURCE_e, LIBCAMERA_IO_CamIspGetAeSource(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_AWB_SOURCE, "ISP API GET AWB_SOURCE", MS_CAM_AWB_SOURCE_Exposure_t, LIBCAMERA_IO_CamIspGetAwbSource(nDevId, nChannel, pData))
        ISP_API_CASE(ID_API_CUS_HISTO_SOURCE, "ISP API GET HISTO_SOURCE", MS_CAM_HISTO_SOURCE_e, MS_CAM_GetHISTO_Source(nDevId, nChannel, pData))
        case ID_API_ISP_DeBugLevel_AE:
            *(MS_S32 *)pData = pIspChData->tAe.tAeDbg.AE_DEBUG_LEVEL;
            break;
        case ID_API_ISP_DeBugLevel_AWB:
            *(MS_S32 *)pData = pIspChData->tAwb.tAwbDbg.AWB_DEBUG_LEVEL;
            break;
        case ID_API_ISP_DeBugLevel_AWB_PERIOD:
            *(u32 *)pData = pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwbPerFrame;
            break;
        case ID_API_ISP_DeBugLevel_AF:
            *(MS_S32 *)pData = pIspChData->tAf.tAfDbg.AF_DEBUG_LEVEL;
            break;
        default:
            ISPMID_ERR("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
            ret = MS_CAM_ERR_UNKNOWN_ID;
            break;
    }

out:
    CameraOS_MutexUnlock(nDevId);
    return ret;
}

void *DrvAlgoGetIqBinBufPtrByChannel(uint uCh, uint nIndex)
{
    if (uCh < 2)
    {
        CamOsPrintf("[%s] nCh=%u, index=%u\n", __FUNCTION__, uCh, nIndex);
    }
    return (void *)0;
}
