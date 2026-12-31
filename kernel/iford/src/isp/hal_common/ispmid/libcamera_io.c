#include <linux/string.h>
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../isplog.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "isp/mhal_vpe_isp.h"
#include "../libcamera.h"
#include "../libcamera_iq_struct.h"
#include "../libcamera_io.h"
#include "../iford/iford_reg_isp0.h"
#include "../iford/iford_reg_isp1.h"
#include "../iford/iford_reg_isp2.h"
#include "../iford/iford_reg_isp_af1.h"
#include "../iford/iford_reg_isp_af.h"
#include "../iford/iford_reg_isp_alsc.h"
#include "../iford/iford_reg_isp_ci.h"
#include "../iford/iford_reg_isp_ct_spk.h"
#include "../iford/iford_reg_isp_decomp.h"
#include "../iford/iford_reg_isp_dnr00.h"
#include "../iford/iford_reg_isp_dnr01.h"
#include "../iford/iford_reg_isp_dnr02.h"
#include "../iford/iford_reg_isp_dnr03.h"
#include "../iford/iford_reg_isp_dnr04.h"
#include "../iford/iford_reg_isp_dnr05.h"
#include "../iford/iford_reg_isp_dnr06.h"
#include "../iford/iford_reg_isp_dnr07.h"
#include "../iford/iford_reg_isp_dobc.h"
#include "../iford/iford_reg_isp_dpc.h"
#include "../iford/iford_reg_isp_ee.h"
#include "../iford/iford_reg_isp_fbcd.h"
#include "../iford/iford_reg_isp_gain1.h"
#include "../iford/iford_reg_isp_hdr1.h"
#include "../iford/iford_reg_isp_hdr.h"
#include "../iford/iford_reg_isp_tnr.h"
#include "../iford/iford_reg_isp_log.h"
#include "../iford/iford_reg_isp_lsc.h"
#include "../iford/iford_reg_isp_mlnr0.h"
#include "../iford/iford_reg_isp_mlnr1.h"
#include "../iford/iford_reg_isp_mload.h"
#include "../iford/iford_reg_isp_patgen.h"
#include "../iford/iford_reg_isp_pxl0.h"
#include "../iford/iford_reg_isp_pxl1.h"
#include "../iford/iford_reg_isp_rgbir.h"
#include "../iford/iford_reg_isp_rot.h"
#include "../iford/iford_reg_isp_shp0.h"
#include "../iford/iford_reg_isp_sta.h"
#include "../iford/iford_reg_isp_tnr_log.h"
#include "../iford/iford_reg_isp_wdr0.h"
#include "../iford/iford_reg_isp_wdr1.h"
#include "../iford/iford_reg_isp_wdr2.h"
#include "../iford/iford_reg_isp_wdr3.h"
#include "../iford/iford_reg_isp_wdr4.h"
#include "../iford/iford_reg_isp_wdr5.h"
#include "../iford/iford_reg_isp_wdr6.h"
#include "../iford/iford_reg_isp_xnr.h"
#include "../iford/iford_reg_isp_xvr2.h"
#include "../iford/iford_reg_isp_xvr.h"
#include "../iford/iford_reg_isp_yee0.h"
#include "../iford/iford_reg_isp_yee10.h"
#include "../iford/iford_reg_isp_yee11.h"
#include "../iford/iford_reg_isp_yee12.h"
#include "../iford/iford_reg_isp_yee1.h"
#include "../iford/iford_reg_isp_yee2.h"
#include "../iford/iford_reg_isp_yuv0.h"
#include "../iford/hal_isp_af.h"
#include "../drv_ms_isp_general.h"
#include "../iford/hal_isp.h"
#include "../iford/hal_isp_shadow.h"
#include "../iford/hal_mload.h"
#include "../mdrv_mload.h"
#include "../drv_isp_shadow.h"
#include "../drv_isp.h"
#include "../iford/dbg_id.h"
#include "../drv_ms_rwcfg.h"
#include "../iford/iq_apiset.h"
#include "../isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../../../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../../../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../../../sensor/hal/chip/iford/inc/hal_sensor_if.h"
#include "../../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "sensor/mi_sensor_internal.h"
#include "../isp_utility.h"
#include "../../../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../../../vif/drv/pub/drv_vif_internal.h"
#include "vif/mi_vif_internal.h"
#include "../libcamera_private.h"
#include "../libcamera_module.h"
#include "../common_isp_private.h"
#include "../iford/iq_struct.h"
#include "../iford/iq_regset.h"
#include "../drv_cam_autowhitebalance_simple.h"
#include "mi_isp_api_id.h"
MS_S32 COMMON_ISP_PROC_FrameMetaDataGetInfo(u32 nIspDevId, u32 nIspCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
int COMMON_ISP_EnableInject3aProcs(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn);
int COMMON_ISP_EnableCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn);
int LIBCAMERA_CameraIspGetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int LIBCAMERA_CameraIspGetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);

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
    u16 uVar1;

    uVar1 = sensorId >> 1;
    if (3 < sensorId)
        uVar1 = 0;
    return uVar1;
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

    pcVal = (const char *)LIBCAMERA_MODULE_GetIspRootPath();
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
    MS_S32 MVar1;
    s32 sVar2;

    MVar1 = COMMON_ISP_PROC_FrameMetaDataGetInfo(nDevId,nChannel,pStatus);
    sVar2 = 0;
    if (MVar1 != 0)
        sVar2 = -0x5fdeddff;
    return sVar2;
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

s32 MS_CAM_ISP_SetEarlyAwbDone(u32 nDevId, u32 nChannel, MS_CAM_EARLY_AWB_DONE_T *ptCamEarlyAwbDone)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraSetEarlyAwbDone(nDevId,nChannel,ptCamEarlyAwbDone);
    sVar2 = 0;
    if (iVar1 != 0)
        sVar2 = -0x5fdeddff;
    return sVar2;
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
    u32 uVar1;
    char *p0;
    u32 uVar2;
    MS_CAM_AF_WINDOW_TYPE_t *pMVar3;
    u32 v0;

    v0 = 0;
    pMVar3 = data;
    do
    {
        if (data->mode == MS_AF_ROI_MODE_MATRIX)
        {
            if (((v0 < data->u32_vertical_block_number - 1) && (v0 != 0xf)) && (pMVar3->stParaAPI[1].start_y <= pMVar3->stParaAPI[0].end_y))
            {
                uVar1 = IspLogGetEn();
                if (-1 < (int)(uVar1 << 0x1e))
                    return -0x5fdeddfd;
                p0 = "id:%d, af win over range, next start_y <= end_y!!\n";
                goto LAB_6002edd2;
            }
            if (v0 < data->u32_vertical_block_number)
                goto LAB_6002eddc;
        }
        else
        {
        LAB_6002eddc:
            if (pMVar3->stParaAPI[0].end_y <= pMVar3->stParaAPI[0].start_y)
            {
                uVar1 = IspLogGetEn();
                if (-1 < (int)(uVar1 << 0x1e))
                    return -0x5fdeddfd;
                p0 = "id:%d, af win over range, end_y <= start_y!!\n";
                goto LAB_6002edd2;
            }
        }
        uVar2 = pMVar3->stParaAPI[0].end_x;
        uVar1 = pMVar3->stParaAPI[0].start_x;
        if (uVar2 <= uVar1)
        {
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1e))
                return -0x5fdeddfd;
            p0 = "id:%d, af win over range, end_x <= start_x!!\n";
        LAB_6002edd2:
            CamOsPrintf(p0,v0);
            return -0x5fdeddfd;
        }
        if (((0x3ff < uVar1) || (0x3ff < uVar2)) || ((0x3ff < pMVar3->stParaAPI[0].start_y || (0x3ff < pMVar3->stParaAPI[0].end_y))))
        {
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1e))
                return -0x5fdeddfd;
            CamOsPrintf("id:%d, af win over range:[0,1023], start_x:%d,start_y:%d,end_x:%d,end_y:%d!!\n", v0,data->stParaAPI[v0].start_x,data->stParaAPI[v0].start_y, data->stParaAPI[v0].end_x,data->stParaAPI[v0].end_y);
            return -0x5fdeddfd;
        }
        v0 = v0 + 1;
        pMVar3 = (MS_CAM_AF_WINDOW_TYPE_t *)&pMVar3->stParaAPI[0].end_x;
        if (v0 == 0x10)
        {
            LIBCAMERA_CameraIspSetAfRoiMode(nDevId,nChannel,data);
            LIBCAMERA_CameraIspSetAfWindow(nDevId,nChannel,data);
            return 0;
        }
    } while ( 1 );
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
    s32 sVar1;
    CameraRawStoreCfg_t tRawStoreCfg;

    memset(&tRawStoreCfg,0,0x80);
    tRawStoreCfg.nPhysAddr[0] = data->u64physical_address;
    tRawStoreCfg.nWidth = data->u32image_width;
    tRawStoreCfg.nHeight = data->u32image_height;
    if (((tRawStoreCfg.nPhysAddr[0] == 0) || (tRawStoreCfg.nWidth == 0)) || (tRawStoreCfg.nHeight == 0))
    {
        sVar1 = -0x5fdeddfa;
    }
    else
    {
        if ((data->u32Node & 0xfffffffd) == 0)
        {
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
            tRawStoreCfg.nPitch[0] = tRawStoreCfg.nWidth << 1;
            tRawStoreCfg.nIsRawStoreAutoMode = 1;
            tRawStoreCfg.u16DmaEn = (u16)data->u32enable;
            tRawStoreCfg.nPitch[1] = tRawStoreCfg.nPitch[0];
            tRawStoreCfg.nPhysAddr[1] = tRawStoreCfg.nPhysAddr[0];
            tRawStoreCfg.u16CropEn = tRawStoreCfg.u16DmaEn;
            tRawStoreCfg.tExtWdmaCrop.width = tRawStoreCfg.nWidth;
            tRawStoreCfg.tExtWdmaCrop.height = tRawStoreCfg.nHeight;
            LIBCAMERA_CameraIspRawStore(nDevId,nChannel,eRawStoreNode_P0HEAD,&tRawStoreCfg);
        }
        sVar1 = 0;
    }
    return sVar1;
}

s32 LIBCAMERA_IO_CamIspGetOutImageCount(u32 nDevId, u32 nChannel, MS_U32 *data)
{
    return LIBCAMERA_CameraIspImageStoreGetCounter(nDevId, nChannel, data);
}

s32 LIBCAMERA_IO_CamIspCaptureHdrRawImage(u32 nDevId, u32 nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage)
{
    s32 sVar1;
    u32 u32PhysicalAddress;

    u32PhysicalAddress = (u32)tHdrRawImage->u64HdrRawPhysicalAddress;
    if (((u32PhysicalAddress == 0 && *(int *)((int)&tHdrRawImage->u64HdrRawPhysicalAddress + 4) == 0) || (tHdrRawImage->u32HdrRawImageWidth == 0)) || (tHdrRawImage->u32HdrRawImageHeight == 0))
    {
        sVar1 = -0x5fdeddfa;
    }
    else
    {
        LIBCAMERA_CameraIspCaptureHdrPipeRawImage(nChannel,tHdrRawImage->u32HdrRawEnable,u32PhysicalAddress, tHdrRawImage->u32HdrRawImageWidth,tHdrRawImage->u32HdrRawImageHeight, tHdrRawImage->u32HdrRawPixelDepth);
        sVar1 = 0;
    }
    return sVar1;
}

s32 LIBCAMERA_IO_CamIspCaptureRawImage(u32 nDevId, u32 nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage)
{
    CameraRawStoreCfg_t tRawStoreCfg;

    memset(&tRawStoreCfg,0,0x80);
    if (ptCapRawImage != NULL)
    {
        tRawStoreCfg.nPhysAddr[0] = ptCapRawImage->u64RawPhysicalAddress;
        if (tRawStoreCfg.nPhysAddr[0] != 0)
        {
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
            tRawStoreCfg.nIsRawStoreAutoMode = 1;
            tRawStoreCfg.u16DmaEn = 1;
            tRawStoreCfg.u16CropEn = 1;
            tRawStoreCfg.eYuvOrder = E_CAMERA_YUV422_UYVY;
            LIBCAMERA_CameraIspRawStore(nDevId,nChannel,eRawStoreNode_P0HEAD,&tRawStoreCfg);
            return 0;
        }
    }
    return -0x5fdeddfa;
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

s32 LIBCAMERA_IO_CamIspGetDoAeCount(u32 nDevId, u32 nChannel, MI_U32 *uDoAeCount)
{
    int iVar1;
    s32 sVar2;

    iVar1 = LIBCAMERA_CameraIspGetDoAeCount(nDevId,nChannel,uDoAeCount);
    sVar2 = 0;
    if (iVar1 != 0)
        sVar2 = -0x5fdeddff;
    return sVar2;
}

s32 LIBCAMERA_IO_CamIspGetIqSize(u32 nDevId, u32 nChannel, MI_U32 *pu32IqSize)
{
    int iVar1;
    s32 sVar2;

    iVar1 = LIBCAMERA_CameraIspGetIqSize(nDevId,nChannel,pu32IqSize);
    sVar2 = 0;
    if (iVar1 != 0)
        sVar2 = -0x5fdeddff;
    return sVar2;
}

s32 LIBCAMERA_IO_CamIspLoadIqData(u32 nDevId, u32 nChannel, MI_PTR pBuf)
{
    int iVar1;
    s32 sVar2;

    iVar1 = LIBCAMERA_CameraReadIqDataToUpperLayer(nDevId,nChannel,pBuf);
    sVar2 = 0;
    if (iVar1 != 0)
        sVar2 = -0x5fdeddff;
    return sVar2;
}

s32 MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter)
{
    CamOsMemcpy(&g_stIspApiCmdFilter, pCmdFilter, 8);
    return 0;
}

s32 LIBCAMERA_IO_EarlyOpenIsValidCmd(u32 nCtlID)
{
    s32 sVar1;

    if (((0xbff < nCtlID - 0x1000U) && (0x9ff < nCtlID - 0x2400U)) && (0x101 < nCtlID - 0x2fffU))
    {
        if (nCtlID - 0x2e00 < 0x200)
        {
            if (nCtlID == 0x2e20)
                return 0;
            if (nCtlID < 0x2e21)
            {
                if (0x2e0a < nCtlID)
                {
                    if (nCtlID == 0x2e18)
                    {
                        sVar1 = 0;
                    }
                    else
                        sVar1 = 5;
                    return sVar1;
                }
                if (0x2e03 < nCtlID)
                {
                    switch (nCtlID)
                    {
                        case 0x2e04:
                        case 0x2e06:
                        case 0x2e08:
                        case 0x2e0a:
                            goto LAB_6002f1b8;
                    }
                }
            }
            else
            {
                switch (nCtlID)
                {
                    case 0x2e2d:
                    case 0x2e2f:
                    case 0x2e30:
                    case 0x2e35:
                    case 0x2e36:
                    case 0x2e38:
                    case 0x2e3c:
                    case 0x2e3d:
                    case 0x2e3e:
                    case 0x2e3f:
                        goto LAB_6002f1b8;
                }
            }
        }
        return 5;
    }
LAB_6002f1b8:
    return 0;
}

s32 MS_CAM_IspApiSet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    MS_BOOL MVar1;
    u32 uVar2;
    char *pcVar3;
    s32 sVar4;
    char *pcVar5;
    int v0;
    int v1;
    IqCfgHandle pIQHandle;
    CommonIspChData_t *pCVar6;
    MS_S32 MVar7;
    CommonIspChData_t **ppCVar8;
    int local_30;

    if ((g_stIspApiCmdFilter.fpIspApiSet != NULL) && (sVar4 = (*g_stIspApiCmdFilter.fpIspApiSet)(nChannel,nCtlID,nSize,pData), sVar4 != -0x5fdeddf7) )
        return sVar4;
    if (nCtlID == 0x2e08)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize == 3)
        {
            MVar7 = LIBCAMERA_IO_CamIspSetCus3aEnable(nDevId,nChannel,pData);
            goto LAB_6002f286;
        }
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            v1 = 3;
            v0 = 0x2e08;
            goto LAB_6002f250;
        }
        goto LAB_6002f574;
    }
    if (nCtlID == 0x2e2d)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize == 1)
        {
            MVar7 = LIBCAMERA_IO_CamIspSetInject3aEnable(nDevId,nChannel,pData);
        }
        else
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e2d,1,nSize);
            MVar7 = 0xe;
        }
        goto LAB_6002f286;
    }
    CameraOS_MutexLock(nDevId);
    pCVar6 = g_stCommonIspDev[nDevId]._pIspChDatas[nChannel];
    if (pCVar6 == NULL)
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            goto LAB_6002f212;
        pcVar3 = "[%s][ERROR - ISP[%d] channel [%d] have NOT been created.\n";
    }
    else
    {
        pIQHandle = pCVar6->tIq[pCVar6->_uIspIqActIndex].hIq;
        if (nCtlID - 0x1400 < 0x400)
        {
            uVar2 = IspLogGetEn();
            if (-1 < (int)(uVar2 << 0x1e))
                goto LAB_6002f212;
            pcVar3 = "[%s][ERROR - ISP[%d] channel [%d] AE handle have NOT been created.\n";
        }
        else if (nCtlID - 0x1800 < 0x400)
        {
            uVar2 = IspLogGetEn();
            if (-1 < (int)(uVar2 << 0x1e))
                goto LAB_6002f212;
            pcVar3 = "[%s][ERROR - ISP[%d] channel [%d] AWB handle have NOT been created.\n";
        }
        else
        {
            if (pIQHandle != (IqCfgHandle)0x0)
            {
                if ((pCVar6->_bIspChnEn == 0) && (sVar4 = LIBCAMERA_IO_EarlyOpenIsValidCmd(nCtlID), sVar4 != 0))
                {
                    uVar2 = IspLogGetEn();
                    if ((int)(uVar2 << 0x1e) < 0)
                        CamOsPrintf("[%s][ERROR - ISP[%d] channel [%d] Cmd ID(%d) is invalid in early CameraOpen\n" ,"MS_CAM_IspApiSet",nDevId,nChannel,nCtlID);
                    CameraOS_MutexUnlock(nDevId);
                    return -0x5fdeddff;
                }
                if ((nCtlID - 0x1000 < 0x1000) || (nCtlID - 0x2400 < 0xa00))
                {
                    MVar7 = DrvAlgo_IQ_IF_ApiSet(nCtlID,(AeHandle)0x0,(AwbHandle)0x0,(AfHandle)0x0,pIQHandle,nSize,pData );
                    if ((0x3ff < nCtlID - 0x2400U) && ((((nCtlID != 0x104e && (nCtlID != 0x1028)) && (nCtlID != 0x1021)) && ((pCVar6 = g_stCommonIspDev[nDevId]._pIspChDatas[nChannel], 0x3ff < nCtlID - 0x1000 || ((int)(pCVar6->eSync3aType << 0x1d) < 0))))))
                    {
                        local_30 = 4;
                        ppCVar8 = g_stCommonIspDev[0]._pIspChDatas;
                        do
                        {
                            MVar1 = COMMON_ISP_IsSameSync3aGroup(pCVar6->eSync3aGroupId,*ppCVar8);
                            if (((MVar1 != 0) && ((nDevId != 0 || (4U - local_30 != nChannel)))) && ((g_nIspDbgSkipFuncFlag & 0x20) == 0))
                                DrvAlgo_IQ_IF_ApiSet(nCtlID,(AeHandle)0x0,(AwbHandle)0x0,(AfHandle)0x0, (*ppCVar8)->tIq[(*ppCVar8)->_uIspIqActIndex].hIq,nSize,pData);
                            local_30 = local_30 + -1;
                            ppCVar8 = ppCVar8 + 1;
                        } while (local_30 != 0);
                    }
                    goto LAB_6002f286;
                }
                if (0x2e3d < nCtlID)
                {
                    switch (nCtlID)
                    {
                        case 0x3000:
                            if (pCVar6 == (CommonIspChData_t *)0xffffff68)
                            {
                                uVar2 = IspLogGetEn();
                                if ((int)(uVar2 << 0x1e) < 0)
                                {
                                    pcVar5 = "MS_CAM_IspApiSet";
                                    pcVar3 = "[%s] - [Warning] AeInfo_t is equal empty pointer.\n";
                                LAB_6002f5da:
                                    CamOsPrintf(pcVar3,pcVar5);
                                }
                            LAB_6002f5d2:
                                MVar7 = -0x5fdeddfe;
                                goto LAB_6002f286;
                            }
                            pCVar6->tAe.tAeDbg.AE_DEBUG_LEVEL = *(MS_S32 *)pData;
                            break;
                        case 0x3001:
                            if (pCVar6 == (CommonIspChData_t *)0xfffffebc)
                            {
                                uVar2 = IspLogGetEn();
                                if ((int)(uVar2 << 0x1e) < 0)
                                {
                                    pcVar3 = "[Warning] %d handle is NULL.\n";
                                    pcVar5 = (char *)0x3001;
                                    goto LAB_6002f5da;
                                }
                                goto LAB_6002f5d2;
                            }
                            pCVar6->tAwb.tAwbDbg.AWB_DEBUG_LEVEL = *(MS_S32 *)pData;
                            break;
                        case 0x3002:
                            pCVar6->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwbPerFrame = *(u32 *)pData;
                            if (100 < g_stCommonIspDev[nDevId]._pIspChDatas[nChannel]->stIsp3aFrameCntInfo. nIsp3aFrameCountDoAwbPerFrame)
                                g_stCommonIspDev[nDevId]._pIspChDatas[nChannel]->stIsp3aFrameCntInfo. nIsp3aFrameCountDoAwbPerFrame = 100;
                            break;
                        case 0x3003:
                            if (pCVar6 == (CommonIspChData_t *)0xfffffe60)
                            {
                                uVar2 = IspLogGetEn();
                                if ((int)(uVar2 << 0x1e) < 0)
                                    CamOsPrintf("[Warning] %d handle is NULL.\n",0x3003);
                            }
                            pCVar6->tAf.tAfDbg.AF_DEBUG_LEVEL = *(MS_S32 *)pData;
                            break;
                        default:
                            goto LAB_6002f356;
                    }
                    MVar7 = 0;
                    goto LAB_6002f286;
                }
                if (nCtlID < 0x2e06)
                {
                LAB_6002f356:
                    uVar2 = IspLogGetEn();
                    if ((int)(uVar2 << 0x1e) < 0)
                        CamOsPrintf("[Err] %s Not support - Ctrl ID = %d\n","MS_CAM_IspApiSet",nCtlID);
                    MVar7 = -0x5fdeddf7;
                }
                else
                {
                    switch (nCtlID)
                    {
                        case 0x2e06:
                            if (nSize == 0x3e)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAeParam(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0x3e;
                                v0 = 0x2e06;
                            LAB_6002f250:
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",v0,v1,nSize);
                            }
                            break;
                        default:
                            goto LAB_6002f356;
                        case 0x2e0a:
                            if (nSize == 0x18)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAwbParam(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e0a,(u32)"(%5d,%5d)\n", 0x18, nSize);
                            break;
                        case 0x2e0b:
                            if (nSize == 4)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAeWindowBlockNumber(nDevId,nChannel,*(MS_CAM_AE_WIN_BLOCK_NUM *)pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e0b;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e0c:
                            if (nSize == 0xc)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAwbSampling(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0xc;
                                v0 = 0x2e0c;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e0e:
                            if (nSize == 0x108)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAfWindow(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0x108;
                                v0 = 0x2e0e;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e0f:
                            if (nSize == 0x54)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAfFilter(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0x54;
                                v0 = 0x2e0f;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e10:
                            if (nSize == 0x5a)
                            {
                                MVar7 = LIBCAMERA_CameraIspSetAfFilterSq(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0x5a;
                                v0 = 0x2e10;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e12:
                            if (nSize == 10)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetHistogramWindow(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 10;
                                v0 = 0x2e12;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e16:
                            if (nSize == 0x20)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspCaptureHdrRawImage(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0x20;
                                v0 = 0x2e16;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e18:
                            if (nSize == 0x18)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspWriteSensorData(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0x18;
                                v0 = 0x2e18;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e21:
                            if (nSize == 0xc)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAfParam(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0xc;
                                v0 = 0x2e21;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e22:
                            if (nSize == 8)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAeWindowBlockRange(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 8;
                                v0 = 0x2e22;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e23:
                            if (nSize == 8)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAwbWindowBlockRange(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 8;
                                v0 = 0x2e23;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e24:
                            if (nSize == 3)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAfYParam(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 3;
                                v0 = 0x2e24;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e25:
                            if (nSize == 4)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAfSource(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e25;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e26:
                            if (nSize == 0xc)
                            {
                                MVar7 = LIBCAMERA_CameraIspSetAfPreFilter(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0xc;
                                v0 = 0x2e26;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e27:
                            if (nSize == 0x1e)
                            {
                                MVar7 = LIBCAMERA_CameraIspSetAfYMap(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0x1e;
                                v0 = 0x2e27;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e28:
                            if (nSize == 0x28)
                            {
                                MVar7 = LIBCAMERA_CameraIspSetAfLdg(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0x28;
                                v0 = 0x2e28;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e29:
                            if (nSize == 2)
                            {
                                MVar7 = LIBCAMERA_CameraIspSetAfBNR(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 2;
                                v0 = 0x2e29;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e2a:
                            if (nSize == 4)
                            {
                                MVar7 = LIBCAMERA_CameraIspSetAfPeakMode(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e2a;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e2f:
                            if (nSize == 4)
                            {
                                MVar7 = MS_CAM_ISP_SetAeStatsPostProcessing(nDevId,nChannel,*(MS_CAM_AE_STATS_POST_PROCESSING_e *)pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e2f;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e30:
                            if (nSize == 4)
                            {
                                MVar7 = MS_CAM_ISP_SetAwbStatsPostProcessing(nDevId,nChannel,*(MS_CAM_AWB_STATS_POST_PROCESSING_e *)pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e30;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e32:
                            if (nSize == 1)
                            {
                                MVar7 = LIBCAMERA_CameraIspSetAfGMode(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 1;
                                v0 = 0x2e32;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e33:
                            if (nSize == 3)
                            {
                                MVar7 = LIBCAMERA_CameraIspSetAfFirFilter(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 3;
                                v0 = 0x2e33;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e35:
                            if (nSize == 4)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAeSource(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e35;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e36:
                            if (nSize == 0xc)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAwbSource(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 0xc;
                                v0 = 0x2e36;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e38:
                            if (nSize == 4)
                            {
                                MVar7 = MS_CAM_SetHISTO_Source(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e38;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e3c:
                            if (nSize == 4)
                            {
                                MVar7 = LIBCAMERA_IO_CamIspSetAeOpMode(nDevId,nChannel,*(CusAeOpMode_e *)pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e3c;
                                goto LAB_6002f250;
                            }
                            break;
                        case 0x2e3d:
                            if (nSize == 4)
                            {
                                MVar7 = MS_CAM_ISP_SetEarlyAwbDone(nDevId,nChannel,pData);
                                goto LAB_6002f286;
                            }
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1e) < 0)
                            {
                                v1 = 4;
                                v0 = 0x2e3d;
                                goto LAB_6002f250;
                            }
                    }
                LAB_6002f574:
                    MVar7 = -0x5fdeddf8;
                }
            LAB_6002f286:
                CameraOS_MutexUnlock(nDevId);
                return MVar7;
            }
            uVar2 = IspLogGetEn();
            if (-1 < (int)(uVar2 << 0x1e))
                goto LAB_6002f212;
            pcVar3 = "[%s][ERROR - ISP[%d] channel [%d] IQ handle have NOT been created.\n";
        }
    }
    CamOsPrintf(pcVar3,"MS_CAM_IspApiSet",nDevId,nChannel);
LAB_6002f212:
    CameraOS_MutexUnlock(nDevId);
    return -0x5fdeddfe;
}

s32 MS_CAM_IspApiGet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    u32 uVar1;
    char *p0;
    s32 sVar2;
    CommonIspChData_t *pCVar3;
    IqCfgHandle pIQHandle;

    if ((g_stIspApiCmdFilter.fpIspApiGet != NULL) && (sVar2 = (*g_stIspApiCmdFilter.fpIspApiGet)(nChannel,nCtlID,nSize,pData), sVar2 != -0x5fdeddf7) )
        return sVar2;
    if (nCtlID == 0x66)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize == 0x40)
        {
            sVar2 = LIBCAMERA_IO_CamIspGetIspRoot(nChannel,pData,0x40);
        }
        else
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x66,0x40,nSize);
            sVar2 = -0x5fdeddf8;
        }
        goto LAB_6002fab4;
    }
    CameraOS_MutexLock(nDevId);
    pCVar3 = g_stCommonIspDev[nDevId]._pIspChDatas[nChannel];
    if (pCVar3 == NULL)
    {
        if ((nCtlID == 0x1002) || (uVar1 = IspLogGetEn(), -1 < (int)(uVar1 << 0x1e)))
            goto LAB_6002faee;
        p0 = "[%s][ERROR - ISP [%d] channel [%d] have NOT been created.\n";
    }
    else
    {
        pIQHandle = pCVar3->tIq[pCVar3->_uIspIqActIndex].hIq;
        if (nCtlID - 0x1400 < 0x400)
        {
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1e))
                goto LAB_6002faee;
            p0 = "[%s][ERROR - ISP[%d] channel [%d] AE handle have NOT been created.\n";
        }
        else if (nCtlID - 0x1800 < 0x400)
        {
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1e))
                goto LAB_6002faee;
            p0 = "[%s][ERROR - ISP[%d] channel [%d] AWB handle have NOT been created.\n";
        }
        else
        {
            if (pIQHandle != (IqCfgHandle)0x0)
            {
                if ((pCVar3->_bIspChnEn == 0) && (sVar2 = LIBCAMERA_IO_EarlyOpenIsValidCmd(nCtlID), sVar2 != 0))
                {
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                        CamOsPrintf("[%s][ERROR - ISP[%d] channel [%d] Cmd ID(%d) is invalid in early CameraOpen\n" ,"MS_CAM_IspApiGet",nDevId,nChannel,nCtlID);
                    CameraOS_MutexUnlock(nDevId);
                    return -0x5fdeddff;
                }
                if ((nCtlID - 0x1000 < 0x1000) || (nCtlID - 0x2400 < 0xa00))
                {
                    sVar2 = 0;
                    DrvAlgo_IQ_IF_ApiGet(nCtlID,(AeHandle)0x0,(AwbHandle)0x0,(AfHandle)0x0,pIQHandle,nSize,pData);
                    goto LAB_6002fab4;
                }
                if (0x2e3f < nCtlID)
                {
                    switch (nCtlID)
                    {
                        case 0x3000:
                            if (pCVar3 == (CommonIspChData_t *)0xffffff68)
                            {
                                uVar1 = IspLogGetEn();
                                if ((int)(uVar1 << 0x1e) < 0)
                                {
                                    CamOsPrintf("[Warning] %d handle is NULL.\n",0x3000);
                                    sVar2 = -0x5fdeddfe;
                                }
                                else
                                    sVar2 = -0x5fdeddfe;
                            }
                            else
                            {
                                sVar2 = 0;
                                *(MS_S32 *)pData = pCVar3->tAe.tAeDbg.AE_DEBUG_LEVEL;
                            }
                            break;
                        case 0x3001:
                            if (pCVar3 == (CommonIspChData_t *)0xfffffebc)
                            {
                                uVar1 = IspLogGetEn();
                                if ((int)(uVar1 << 0x1e) < 0)
                                {
                                    CamOsPrintf("[Warning] %d handle is NULL.\n",0x3001);
                                    sVar2 = -0x5fdeddfe;
                                }
                                else
                                    sVar2 = -0x5fdeddfe;
                            }
                            else
                            {
                                sVar2 = 0;
                                *(MS_S32 *)pData = pCVar3->tAwb.tAwbDbg.AWB_DEBUG_LEVEL;
                            }
                            break;
                        case 0x3002:
                            sVar2 = 0;
                            *(u32 *)pData = pCVar3->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwbPerFrame;
                            break;
                        case 0x3003:
                            if (pCVar3 == (CommonIspChData_t *)0xfffffe60)
                            {
                                uVar1 = IspLogGetEn();
                                if ((int)(uVar1 << 0x1e) < 0)
                                    CamOsPrintf("[Warning] %d handle is NULL.\n",0x3003);
                                *(u32 *)pData = 0;
                            }
                            sVar2 = 0;
                            *(MS_S32 *)pData = pCVar3->tAf.tAfDbg.AF_DEBUG_LEVEL;
                            break;
                        default:
                            goto LAB_6002fbb0;
                    }
                    goto LAB_6002fab4;
                }
                if (nCtlID < 0x2e01)
                {
                LAB_6002fbb0:
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        CamOsPrintf("[Err] %s Not support - Ctrl ID = %d\n","MS_CAM_IspApiGet",nCtlID);
                        sVar2 = -0x5fdeddf7;
                    }
                    else
                        sVar2 = -0x5fdeddf7;
                }
                else
                {
                    switch (nCtlID)
                    {
                        case 0x2e01:
                            if (nSize == 0xb408)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAeHwAvgStats(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e01,0xb408, nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e02:
                            if (nSize == 0x100)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetHistoHwStats(nDevId,nChannel,pData,0);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e02,0x100,nSize );
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e03:
                            if (nSize == 0x100)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetHistoHwStats(nDevId,nChannel,pData,1);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e03,0x100,nSize );
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e04:
                            if (nSize == 0x70)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAeInitStatus(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e04,0x70,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e05:
                            if (nSize == 0x5f)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAeStatus(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e05,0x5f,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        default:
                            goto LAB_6002fbb0;
                        case 0x2e07:
                            if (nSize == 0x8708)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAwbHwAvgStats(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e07,0x8708, nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e09:
                            if (nSize == 0x3b)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAwbStatus(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e09,0x3b,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e0b:
                            if (nSize == 4)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAeWindowBlockNumber(nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e0b,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e0c:
                            if (nSize == 0xc)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAwbSampling(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e0c,0xc,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e0d:
                            if (nSize == 0x1c00)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAfHwStats(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e0d,0x1c00, nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e0e:
                            if (nSize == 0x108)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAfWindow(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e0e,0x108,nSize );
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e0f:
                            if (nSize == 0x54)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAfFilter(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e0f,0x54,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e10:
                            if (nSize == 0x5a)
                            {
                                sVar2 = LIBCAMERA_CameraIspGetAfFilterSq(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e10,0x5a,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e12:
                            if (nSize == 10)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetHistogramWindow(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e12,10,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e13:
                            if (nSize == 0x10)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetImageResolution(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e13,0x10,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e14:
                            if (nSize == 0x20)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspEnableOutImage(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e14,0x20,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e15:
                            if (nSize == 4)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetOutImageCount(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e15,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e17:
                            if (nSize == 0x18)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetFrameMetaInfo(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e17,0x18,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e18:
                            if (nSize == 0x18)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspReadSensorData(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e18,0x18,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e19:
                            if (nSize == 0x8708)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAwbHwAvgStatsShort(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e19,0x8708, nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e1a:
                            if (nSize == 0x10)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspCaptureRawImage(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e1a,0x10,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e1e:
                            if (nSize == 0x200)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetRgbIrHistoHwStats(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e1e,0x200,nSize );
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e20:
                            if (nSize == 0x10)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAfStatus(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e20,0x10,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e22:
                            if (nSize == 8)
                            {
                                sVar2 = 0;
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e22,8,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e23:
                            if (nSize == 8)
                            {
                                sVar2 = 0;
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e23,8,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e24:
                            if (nSize == 3)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAfYParam(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e24,3,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e25:
                            if (nSize == 4)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAfSource(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e25,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e26:
                            if (nSize == 0xc)
                            {
                                sVar2 = LIBCAMERA_CameraIspGetAfPreFilter(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e26,0xc,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e27:
                            if (nSize == 0x1e)
                            {
                                sVar2 = LIBCAMERA_CameraIspGetAfYMap(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e27,0x1e,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e28:
                            if (nSize == 0x28)
                            {
                                sVar2 = LIBCAMERA_CameraIspGetAfLdg(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e28,0x28,nSize) ;
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e29:
                            if (nSize == 2)
                            {
                                sVar2 = LIBCAMERA_CameraIspGetAfBNR(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e29,2,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e2a:
                            if (nSize == 4)
                            {
                                sVar2 = LIBCAMERA_CameraIspGetAfPeakMode(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e2a,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e2b:
                            if (nSize == 0x100)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetHistoHwStats(nDevId,nChannel,pData,2);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e2b,0x100,nSize );
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e2c:
                            if (nSize == 0x100)
                            {
                                sVar2 = 0;
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e2c,0x100,nSize );
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e2e:
                            if (nSize == 0x200)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetVipHistoHwStats(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e2e,0x200,nSize );
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e31:
                            if (nSize == 0x800)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAfWinPixelCount(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e31,0x800,nSize );
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e32:
                            if (nSize == 1)
                            {
                                sVar2 = LIBCAMERA_CameraIspSetAfGMode(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e32,1,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e33:
                            if (nSize == 3)
                            {
                                sVar2 = LIBCAMERA_CameraIspGetAfFirFilter(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e33,3,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e34:
                            if (nSize == 8)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetInputSize(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e34,8,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e35:
                            if (nSize == 4)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAeSource(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e35,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e36:
                            if (nSize == 0xc)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetAwbSource(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e36,0xc,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e38:
                            if (nSize == 4)
                            {
                                sVar2 = MS_CAM_GetHISTO_Source(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e38,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e3b:
                            if (nSize == 4)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetDoAeCount(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e3b,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e3e:
                            if (nSize == 4)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspGetIqSize(nDevId,nChannel,pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e3e,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                            break;
                        case 0x2e3f:
                            if (nSize == 4)
                            {
                                sVar2 = LIBCAMERA_IO_CamIspLoadIqData(nDevId,nChannel,*(MI_PTR *)pData);
                                goto LAB_6002fab4;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                CamOsPrintf("[Err] %d Size not match (correct,input) = (%5d,%5d)\n",0x2e3f,4,nSize);
                                sVar2 = -0x5fdeddf8;
                                goto LAB_6002fab4;
                            }
                    }
                    sVar2 = -0x5fdeddf8;
                }
            LAB_6002fab4:
                CameraOS_MutexUnlock(nDevId);
                return sVar2;
            }
            uVar1 = IspLogGetEn();
            if (-1 < (int)(uVar1 << 0x1e))
                goto LAB_6002faee;
            p0 = "[%s][ERROR - ISP[%d] channel [%d] IQ handle have NOT been created.\n";
        }
    }
    CamOsPrintf(p0,"MS_CAM_IspApiGet",nDevId,nChannel);
LAB_6002faee:
    CameraOS_MutexUnlock(nDevId);
    return -0x5fdeddfe;
}

void *DrvAlgoGetIqBinBufPtrByChannel(uint uCh, uint nIndex)
{
    if (uCh < 2)
    {
        CamOsPrintf("[%s] nCh=%u, index=%u\n", __FUNCTION__, uCh, nIndex);
    }
    return (void *)0;
}
