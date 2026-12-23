#include "../../../common/mhal_common.h"
#include "../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/hal/infinity6c/inc/camalgo/iq_apiset.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../../ispalgo/hal/infinity6c/pub/mi_isp_iq_datatype.h"
#include "../../pub/libcamera_io.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr00.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr01.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr02.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_3dnr03.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_af1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_alsc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ci.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ct_spk.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_decomp.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_dpc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ee.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fbcd.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_fpn.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_gain1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_hdr1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_ldc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_log.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_lsc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mlnr1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_mload.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_patgen.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_pxl1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rgbir.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_rot.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_shp.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_sta.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_tnr.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_vif.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_wdr2.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_xvr.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee00.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee01.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee02.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee10.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee11.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yee12.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp_yuv.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp0.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp1.h"
#include "../../../isp/hal/infinity6c/pub/Infinity6c_reg_isp2.h"
#include "../../../isp/hal/infinity6c/pub/hal_isp_af.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/hal/infinity6c/pub/hal_isp.h"
#include "../../../isp/hal/infinity6c/pub/hal_isp_shadow.h"
#include "../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../../ispalgo/hal/infinity6c/inc/common/dbg_id.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../inc/isp_utility.h"
#include "../../inc/libcamera_private.h"
#include "../../../ispalgo/hal/infinity6c/inc/camalgo/iq_struct.h"
#include "../../../ispalgo/hal/infinity6c/inc/camalgo/iq_regset.h"
#include "mi_isp_api_id.h"

#define MS_CAM_SUCCESS              (0)
#define MS_CAM_ERR_NOT_SUPPORT      ((s32)0xA0212201)
#define MS_CAM_ERR_FAIL             ((s32)0xA0212202)
#define MS_CAM_ERR_INVALID_PARAM    ((s32)0xA0212203)
#define MS_CAM_ERR_NULL_PTR         ((s32)0xA0212206)
#define MS_CAM_ERR_SIZE_MISMATCH    ((s32)0xA0212208)
#define MS_CAM_ERR_UNKNOWN_ID       ((s32)0xA0212209)

#define ISP_SKIP_FUNC_ALGO_API      (0x1 << 5)

#define ISPMID_ERR(fmt, args...)                \
    do {                                        \
        if (IspLogGetEn() & 0x2)                \
            CamOsPrintf(fmt, ##args);           \
    } while (0)

extern IspMidHandle_t g_tIspMidHandler[1];
extern unsigned int g_nIspSkipFuncFlag;

int CameraGetAeStats(u32 nDevId, int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int CameraGetAwbStats(u32 nDevId, int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int CameraGetHistoStats(u32 nDevId, int nCh, int nHistoSel, unsigned int nBufSize, u16 *pHisto);
int CameraGetAfStats(u32 nDevId, int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num);
int CameraGetRgbIrHistoStats(u32 nDevId, int nCh, unsigned int nBufSize, u16 *pHisto);
int CameraGetVipHistoStats(u32 nDevId, int nCh, unsigned int nBufSize, u16 *pHisto);
int CameraSetAF_ROI_Mode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);
int CameraGetAF_ROI_Mode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);
int CameraSetAFBNR(u32 nDevId, int nCh, const void *data);
int CameraGetAFBNR(u32 nDevId, int nCh, void *data);
int CameraSetAF_YParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata);
int CameraGetAF_YParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata);
int CameraSetAF_Source(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata);
int CameraGetAF_Source(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata);
int CameraSetAE_Source(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata);
int CameraGetAE_Source(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata);
int CameraSetAWB_Source(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_SE_LE_t *pdata);
int CameraGetAWB_Source(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_SE_LE_t *pdata);
int CameraSetAFWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int CameraGetAFWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int CameraGetAfWinPixelCount(u32 nDevId, int nCh, MS_CAM_AF_WIN_PX_CNT_TYPE_t *pdata);
int CameraSetAFFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int CameraGetAFFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int CameraSetAFFilterSq(u32 nDevId, int nCh, const void *data);
int CameraGetAFFilterSq(u32 nDevId, int nCh, void *data);
int CameraSetAFPreFilter(u32 nDevId, int nCh, const void *data);
int CameraGetAFPreFilter(u32 nDevId, int nCh, void *data);
int CameraSetAFFirFilter(u32 nDevId, int nCh, const void *data);
int CameraGetAFFirFilter(u32 nDevId, int nCh, void *data);
int CameraSetAFYMap(u32 nDevId, int nCh, const void *data);
int CameraGetAFYMap(u32 nDevId, int nCh, void *data);
int CameraSetAFLdg(u32 nDevId, int nCh, const void *data);
int CameraGetAFLdg(u32 nDevId, int nCh, void *data);
int CameraSetAFPeakMode(u32 nDevId, int nCh, const void *data);
int CameraGetAFPeakMode(u32 nDevId, int nCh, void *data);
int CameraSetAFGMode(u32 nDevId, int nCh, const void *data);
int CameraGetAFGMode(u32 nDevId, int nCh, void *data);
int CameraGetAeInitStatus(u32 nDevId, int nCh, CusAeInitParam_t *pStatus);
int CameraGetAeCurStatus(u32 nDevId, int nCh, CusAEInfo_t *pStatus);
int CameraSetAeParam(u32 nDevId, int nCh, CusAEResult_t *pInput);
int CameraGetAwbCurStatus(u32 nDevId, int nCh, CusAWBInfo_t *pStatus);
int CameraSetAwbParam(u32 nDevId, int nCh, CusAwbOutput_t *pParam);
int CameraSetAeWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY);
int CameraSetAeWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect);
int CameraSetAwbWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio);
int CameraSetAwbWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect);
int CameraGetAwbWinBlock(u32 nDevId, int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio);
int CameraSetHistoWins(u32 nDevId, int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraGetHistoWins(u32 nDevId, int nCh, MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraGetAfCurStatus(u32 nDevId, int nCh, CusAFInfo_t *pStatus);
int CameraSetAfParam(u32 nDevId, int nCh, CusAfResult_t *pInput);
int CameraGetInputSize(u32 nDevId, int nCh, MS_CAM_AE_AWB_CROP_SIZE *pSize);
int CameraIsp_EnableCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn);
int CameraIspEnableInject3AMode(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn);
int CameraIsp_SensorI2cRead(u32 nDevId, unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_SensorI2cWrite(u32 nDevId, unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_GetFrameMetaDataInfo(u32 nDevId, u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
int CameraISP_ImageGetResolution(u32 nDevId, u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth);
int CameraISP_ImageStoreGetCounter(u32 nDevId, u32 u32Channel, u32 *pu32IspImageStoreCounter);
int CameraISP_ImageStoreEnable(u32 nDevId, u32 u32Channel, u32 u32Enable, ss_miu_addr_t u64PhysicalAddr, u32 u32Width, u32 u32Height, u32 u32Node);
int CameraIsp_CaptureHdrPipeRawImage(u32 nDevId, u32 u32nChannel, u32 u32Enable, ss_miu_addr_t u64PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth);
int CameraIsp_CaptureRawImage(u32 nDevId, u32 u32nChannel, u32 u32Pipe, ss_miu_addr_t u64PhysicalAddress);
const char *_GetIspRootPath(void);

s32 MS_CAM_SetRotate(u32 nChannel, MS_CAM_ROTATIONTYPE *RotateType);
s32 MS_CAM_GetIspRoot(u32 nChannel, char *pIspRoot, u32 u32MaxStrLen);
s32 MS_CAM_ISP_GetAeHwAvgStats(u32 nDevId, u32 nChannel, ISP_AE_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetAwbHwAvgStats(u32 nDevId, u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetAwbHwAvgStatsShort(u32 nDevId, u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetHistoHwStats(u32 nDevId, u32 nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, u32 nHistoSel);
s32 MS_CAM_ISP_GetRgbIrHistoHwStats(u32 nDevId, u32 nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetVipHistoHwStats(u32 nDevId, u32 nChannel, ISP_VIP_HISTO_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetAeInitStatus(u32 nDevId, u32 nChannel, CusAeInitParam_t *pStatus);
s32 MS_CAM_ISP_GetAeStatus(u32 nDevId, u32 nChannel, CusAEInfo_t *pStatus);
s32 MS_CAM_ISP_SetAeParam(u32 nDevId, u32 nChannel, CusAEResult_t *pParam);
s32 MS_CAM_ISP_GetAwbStatus(u32 nDevId, u32 nChannel, CusAWBInfo_t *pStatus);
s32 MS_CAM_ISP_SetAwbParam(u32 nDevId, u32 nChannel, CusAWBResult_t *pParam);
s32 MS_CAM_ISP_GetAfStatus(u32 nDevId, u32 nChannel, CusAFInfo_t *pStatus);
s32 MS_CAM_ISP_SetAfParam(u32 nDevId, u32 nChannel, CusAfResult_t *pParam);
s32 MS_CAM_ISP_GetInputSize(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pSize);
s32 MS_CAM_ISP_SetInject3AEnable(u32 nDevId, u32 nChannel, CusInject3AEnable_t *pParam);
s32 MS_CAM_ISP_SetCus3AEnable(u32 nDevId, u32 nChannel, Cus3AEnable_t *pParam);
s32 MS_CAM_ISP_GetFrameMetaInfo(u32 nDevId, u32 nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus);
s32 MS_CAM_ISP_ReadSensorData(u32 nDevId, u32 nChannel, CusSensorI2cParam *pParam);
s32 MS_CAM_ISP_WriteSensorData(u32 nDevId, u32 nChannel, CusSensorI2cParam *pParam);
s32 MS_CAM_ISP_SetAWBWindowBlockRange(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize);
inline s32 MS_CAM_ISP_SetAEWindowBlockNumber(u32 nDevId, u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM eBlkNum);
inline s32 MS_CAM_ISP_GetAEWindowBlockNumber(u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM *eBlkNum);
s32 MS_CAM_ISP_SetAEWindowBlockRange(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize);
inline s32 MS_CAM_ISP_SetHistogramWindow(u32 nDevId, u32 nChannel, const MS_CAM_AE_HIST_WIN *HistWin);
inline s32 MS_CAM_ISP_GetHistogramWindow(u32 nDevId, u32 nChannel, MS_CAM_AE_HIST_WIN *HistWin);
s32 MS_CAM_ISP_SetAWBSampling(u32 nDevId, u32 nChannel, const MS_AWB_Sample_t *data);
inline s32 MS_CAM_ISP_GetAWBSampling(u32 nDevId, u32 nChannel, MS_AWB_Sample_t *data);
s32 MS_CAM_ISP_GetAfHwStats(u32 nDevId, u32 nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo);
s32 MS_CAM_SetAFWindow(u32 nDevId, u32 nChannel, MS_CAM_AF_WINDOW_TYPE_t *data);
s32 MS_CAM_GetAFWindow(u32 nDevId, u32 nChannel, MS_CAM_AF_WINDOW_TYPE_t *data);
inline s32 MS_CAM_GetAfWinPixelCount(u32 nDevId, u32 nChannel, MS_CAM_AF_WIN_PX_CNT_TYPE_t *data);
inline s32 MS_CAM_SetAFFilter(u32 nDevId, u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr);
inline s32 MS_CAM_GetAFFilter(u32 nDevId, u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr);
inline s32 MS_CAM_SetAF_YParam(u32 nDevId, u32 nChannel, MS_CAM_AF_YPARAM *data);
inline s32 MS_CAM_GetAF_YParam(u32 nDevId, u32 nChannel, MS_CAM_AF_YPARAM *data);
inline s32 MS_CAM_SetAF_Source(u32 nDevId, u32 nChannel, MS_CAM_AF_SOURCE_e *data);
inline s32 MS_CAM_GetAF_Source(u32 nDevId, u32 nChannel, MS_CAM_AF_SOURCE_e *data);
inline s32 MS_CAM_SetAE_Source(u32 nDevId, u32 nChannel, MS_CAM_AE_SOURCE_e *data);
inline s32 MS_CAM_GetAE_Source(u32 nDevId, u32 nChannel, MS_CAM_AE_SOURCE_e *data);
inline s32 MS_CAM_SetAWB_Source(u32 nDevId, u32 nChannel, MS_CAM_AWB_SOURCE_SE_LE_t *data);
inline s32 MS_CAM_GetAWB_Source(u32 nDevId, u32 nChannel, MS_CAM_AWB_SOURCE_SE_LE_t *data);
s32 MS_CAM_GetImageResolution(u32 nDevId, u32 nChannel, MS_CAM_IMAGE_RESOLUTION *data);
s32 MS_CAM_EnableIspOutImage(u32 nDevId, u32 nChannel, MS_CAM_ISP_OUT_IMAGE *data);
inline s32 MS_CAM_GetIspOutImageCount(u32 nDevId, u32 nChannel, MS_U32 *data);
s32 MS_CAM_CaptureHdrRawImage(u32 nDevId, u32 nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage);
s32 MS_CAM_CaptureRawImage(u32 nDevId, u32 nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage);
s32 MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter);
inline s32 MS_CAM_EarlyCameraOpen_IsValidCmd(u32 nCtlID);
s32 MS_CAM_IspApiSet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
s32 MS_CAM_IspApiGet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
int DrvAlgoLoadFlashApiBin(unsigned int bIsDayNightMode);
void *DrvAlgoGetIqBinBufPtr(unsigned int nIndex);

s32 MS_CAM_SetRotate(u32 nChannel, MS_CAM_ROTATIONTYPE *RotateType)
{
    s32 ret = MS_CAM_ERR_NOT_SUPPORT;

    ISPMID_ERR("[%s] - [ERROR] I5 API not support.\n", __FUNCTION__);
    return ret;
}

s32 MS_CAM_GetIspRoot(u32 nChannel, char *pIspRoot, u32 u32MaxStrLen)
{
    int n;

    n = CamOsSnprintf(pIspRoot, u32MaxStrLen, "%s", _GetIspRootPath());
    if (n < 0)
        return MS_CAM_ERR_FAIL;

    return MS_CAM_SUCCESS;
}

s32 MS_CAM_ISP_GetAeHwAvgStats(u32 nDevId, u32 nChannel, ISP_AE_HW_STATISTICS_t *pStats)
{
    s32 ret = MS_CAM_SUCCESS;

    if (!CameraGetAeStats(nDevId, nChannel, 0, sizeof(pStats->nAvg), pStats->nAvg, &pStats->nBlkX, &pStats->nBlkY))
        ret = MS_CAM_ERR_NOT_SUPPORT;

    return ret;
}

s32 MS_CAM_ISP_GetAwbHwAvgStats(u32 nDevId, u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats)
{
    s32 ret = MS_CAM_SUCCESS;

    if (!CameraGetAwbStats(nDevId, nChannel, 0, sizeof(pStats->nAvg), pStats->nAvg, &pStats->nBlkX, &pStats->nBlkY))
        ret = MS_CAM_ERR_NOT_SUPPORT;

    return ret;
}

s32 MS_CAM_ISP_GetAwbHwAvgStatsShort(u32 nDevId, u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats)
{
    s32 ret = MS_CAM_SUCCESS;

    if (!CameraGetAwbStats(nDevId, nChannel, 1, sizeof(pStats->nAvg), pStats->nAvg, &pStats->nBlkX, &pStats->nBlkY))
        ret = MS_CAM_ERR_NOT_SUPPORT;

    return ret;
}

s32 MS_CAM_ISP_GetHistoHwStats(u32 nDevId, u32 nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, u32 nHistoSel)
{
    s32 ret = MS_CAM_SUCCESS;

    if (!CameraGetHistoStats(nDevId, nChannel, nHistoSel, sizeof(pStats->nHisto), pStats->nHisto))
        ret = MS_CAM_ERR_NOT_SUPPORT;

    return ret;
}

s32 MS_CAM_ISP_GetRgbIrHistoHwStats(u32 nDevId, u32 nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats)
{
    s32 ret = MS_CAM_SUCCESS;

    if (!CameraGetRgbIrHistoStats(nDevId, nChannel, sizeof(pStats->nHisto), pStats->nHisto))
        ret = MS_CAM_ERR_NOT_SUPPORT;

    return ret;
}

s32 MS_CAM_ISP_GetVipHistoHwStats(u32 nDevId, u32 nChannel, ISP_VIP_HISTO_HW_STATISTICS_t *pStats)
{
    s32 ret = MS_CAM_SUCCESS;

    if (!CameraGetVipHistoStats(nDevId, nChannel, sizeof(pStats->nHisto), pStats->nHisto))
        ret = MS_CAM_ERR_NOT_SUPPORT;

    return ret;
}

s32 MS_CAM_ISP_GetAeInitStatus(u32 nDevId, u32 nChannel, CusAeInitParam_t *pStatus)
{
    s32 ret = CameraGetAeInitStatus(nDevId, nChannel, pStatus);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_GetAeStatus(u32 nDevId, u32 nChannel, CusAEInfo_t *pStatus)
{
    s32 ret = CameraGetAeCurStatus(nDevId, nChannel, pStatus);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_SetAeParam(u32 nDevId, u32 nChannel, CusAEResult_t *pParam)
{
    s32 ret = CameraSetAeParam(nDevId, nChannel, pParam);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_GetAwbStatus(u32 nDevId, u32 nChannel, CusAWBInfo_t *pStatus)
{
    s32 ret = CameraGetAwbCurStatus(nDevId, nChannel, pStatus);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_SetAwbParam(u32 nDevId, u32 nChannel, CusAWBResult_t *pParam)
{
    s32 ret = CameraSetAwbParam(nDevId, nChannel, (CusAwbOutput_t *)pParam);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_GetAfStatus(u32 nDevId, u32 nChannel, CusAFInfo_t *pStatus)
{
    s32 ret = CameraGetAfCurStatus(nDevId, nChannel, pStatus);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_SetAfParam(u32 nDevId, u32 nChannel, CusAfResult_t *pParam)
{
    s32 ret = CameraSetAfParam(nDevId, nChannel, pParam);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_GetInputSize(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pSize)
{
    s32 ret = CameraGetInputSize(nDevId, nChannel, pSize);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_SetInject3AEnable(u32 nDevId, u32 nChannel, CusInject3AEnable_t *pParam)
{
    s32 ret = CameraIspEnableInject3AMode(nDevId, nChannel, pParam);

    return (ret == 0) ? MS_CAM_SUCCESS : 5;
}

s32 MS_CAM_ISP_SetCus3AEnable(u32 nDevId, u32 nChannel, Cus3AEnable_t *pParam)
{
    s32 ret = CameraIsp_EnableCus3A(nDevId, nChannel, pParam);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_GetFrameMetaInfo(u32 nDevId, u32 nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus)
{
    s32 ret = CameraIsp_GetFrameMetaDataInfo(nDevId, nChannel, pStatus);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_ReadSensorData(u32 nDevId, u32 nChannel, CusSensorI2cParam *pParam)
{
    s32 ret = CameraIsp_SensorI2cRead(nDevId, nChannel, pParam);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_WriteSensorData(u32 nDevId, u32 nChannel, CusSensorI2cParam *pParam)
{
    s32 ret = CameraIsp_SensorI2cWrite(nDevId, nChannel, pParam);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_ISP_SetAWBWindowBlockRange(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize)
{
    s32 ret;
    RECT_t stRect;

    stRect.x = pstAeAwbCropSize->u2CropX;
    stRect.y = pstAeAwbCropSize->u2CropY;
    stRect.w = pstAeAwbCropSize->u2CropW;
    stRect.h = pstAeAwbCropSize->u2CropH;
    ret = CameraSetAwbWinBlockRange(nDevId, nChannel, &stRect);

    return ret;
}

inline s32 MS_CAM_ISP_SetAEWindowBlockNumber(u32 nDevId, u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM eBlkNum)
{
    s32 ret;
    u32 AE_WIN_LIST[7][2] = {
        {16, 24},
        {32, 24},
        {64, 48},
        {64, 45},
        {128, 80},
        {128, 90},
        {32, 32},
    };

    if (eBlkNum > MS_AE_32x32)
    {
        ISPMID_ERR("%s, ch:%u eBlkNum %d is over range.\n", __func__, nChannel, eBlkNum);
        return -1;
    }

    ret = CameraSetAeWinBlock(nDevId, nChannel, AE_WIN_LIST[eBlkNum][0], AE_WIN_LIST[eBlkNum][1]);

    return ret;
}

inline s32 MS_CAM_ISP_GetAEWindowBlockNumber(u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM *eBlkNum)
{
    s32 ret = MS_CAM_SUCCESS;

    return ret;
}

s32 MS_CAM_ISP_SetAEWindowBlockRange(u32 nDevId, u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize)
{
    s32 ret;
    RECT_t stRect;

    stRect.x = pstAeAwbCropSize->u2CropX;
    stRect.y = pstAeAwbCropSize->u2CropY;
    stRect.w = pstAeAwbCropSize->u2CropW;
    stRect.h = pstAeAwbCropSize->u2CropH;
    ret = CameraSetAeWinBlockRange(nDevId, nChannel, &stRect);

    return ret;
}

inline s32 MS_CAM_ISP_SetHistogramWindow(u32 nDevId, u32 nChannel, const MS_CAM_AE_HIST_WIN *HistWin)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraSetHistoWins(nDevId, nChannel, HistWin);

    return ret;
}

inline s32 MS_CAM_ISP_GetHistogramWindow(u32 nDevId, u32 nChannel, MS_CAM_AE_HIST_WIN *HistWin)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraGetHistoWins(nDevId, nChannel, HistWin);

    return ret;
}

s32 MS_CAM_ISP_SetAWBSampling(u32 nDevId, u32 nChannel, const MS_AWB_Sample_t *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraSetAwbWinBlock(nDevId, nChannel, data->SizeX, data->SizeY, data->IncRatio);

    return ret;
}

inline s32 MS_CAM_ISP_GetAWBSampling(u32 nDevId, u32 nChannel, MS_AWB_Sample_t *data)
{
    s32 ret = MS_CAM_SUCCESS;
    u32 nBlkNumX, nBlkNumY;
    u8 acc_enh_ratio;

    if (data)
    {
        CameraGetAwbWinBlock(nDevId, nChannel, &nBlkNumX, &nBlkNumY, &acc_enh_ratio);
        data->SizeX = nBlkNumX;
        data->SizeY = nBlkNumY;
        data->IncRatio = acc_enh_ratio;
    }

    return ret;
}

s32 MS_CAM_ISP_GetAfHwStats(u32 nDevId, u32 nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo)
{
    s32 ret = MS_CAM_SUCCESS;
    u32 u32row_num;

    for (u32row_num = 0; u32row_num < 16; u32row_num++)
        CameraGetAfStats(nDevId, nChannel, sizeof(MS_CAM_AF_STATS_ONE_ROW), &AFInfo->af_stats[u32row_num], u32row_num);

    return ret;
}

s32 MS_CAM_SetAFWindow(u32 nDevId, u32 nChannel, MS_CAM_AF_WINDOW_TYPE_t *data)
{
    s32 ret = MS_CAM_SUCCESS;
    u8 Win_id;

    for (Win_id = 0; Win_id < 16; Win_id++)
    {
        if (data->mode == MS_AF_ROI_MODE_MATRIX)
        {
            if ((Win_id != 15) && (data->stParaAPI[Win_id + 1].start_y <= data->stParaAPI[Win_id].end_y))
            {
                ISPMID_ERR("id:%d, af win over range, next start_y <= end_y!!\n", Win_id);
                return MS_CAM_ERR_INVALID_PARAM;
            }

            if (data->stParaAPI[Win_id].end_y <= data->stParaAPI[Win_id].start_y)
            {
                ISPMID_ERR("id:%d, af win over range, end_y <= start_y!!\n", Win_id);
                return MS_CAM_ERR_INVALID_PARAM;
            }
        }

        if ((data->stParaAPI[Win_id].start_x > 1023) || (data->stParaAPI[Win_id].end_x > 1023) || (data->stParaAPI[Win_id].start_y > 1023) || (data->stParaAPI[Win_id].end_y > 1023))
        {
            ISPMID_ERR("id:%d, af win over range:[0,1023], start_x:%d,start_y:%d,end_x:%d,end_y:%d!!\n", Win_id, data->stParaAPI[Win_id].start_x, data->stParaAPI[Win_id].start_y, data->stParaAPI[Win_id].end_x, data->stParaAPI[Win_id].end_y);
            return MS_CAM_ERR_INVALID_PARAM;
        }
    }

    CameraSetAF_ROI_Mode(nDevId, nChannel, data);
    CameraSetAFWindow(nDevId, nChannel, data);

    return ret;
}

s32 MS_CAM_GetAFWindow(u32 nDevId, u32 nChannel, MS_CAM_AF_WINDOW_TYPE_t *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraGetAF_ROI_Mode(nDevId, nChannel, data);
    CameraGetAFWindow(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_GetAfWinPixelCount(u32 nDevId, u32 nChannel, MS_CAM_AF_WIN_PX_CNT_TYPE_t *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraGetAfWinPixelCount(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_SetAFFilter(u32 nDevId, u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraSetAFFilterAttr(nDevId, nChannel, AFAttr);

    return ret;
}

inline s32 MS_CAM_GetAFFilter(u32 nDevId, u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraGetAFFilterAttr(nDevId, nChannel, AFAttr);

    return ret;
}

inline s32 MS_CAM_SetAF_YParam(u32 nDevId, u32 nChannel, MS_CAM_AF_YPARAM *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraSetAF_YParam(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_GetAF_YParam(u32 nDevId, u32 nChannel, MS_CAM_AF_YPARAM *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraGetAF_YParam(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_SetAF_Source(u32 nDevId, u32 nChannel, MS_CAM_AF_SOURCE_e *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraSetAF_Source(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_GetAF_Source(u32 nDevId, u32 nChannel, MS_CAM_AF_SOURCE_e *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraGetAF_Source(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_SetAE_Source(u32 nDevId, u32 nChannel, MS_CAM_AE_SOURCE_e *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraSetAE_Source(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_GetAE_Source(u32 nDevId, u32 nChannel, MS_CAM_AE_SOURCE_e *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraGetAE_Source(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_SetAWB_Source(u32 nDevId, u32 nChannel, MS_CAM_AWB_SOURCE_SE_LE_t *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraSetAWB_Source(nDevId, nChannel, data);

    return ret;
}

inline s32 MS_CAM_GetAWB_Source(u32 nDevId, u32 nChannel, MS_CAM_AWB_SOURCE_SE_LE_t *data)
{
    s32 ret = MS_CAM_SUCCESS;

    CameraGetAWB_Source(nDevId, nChannel, data);

    return ret;
}

s32 MS_CAM_GetImageResolution(u32 nDevId, u32 nChannel, MS_CAM_IMAGE_RESOLUTION *data)
{
    s32 ret;

    ret = CameraISP_ImageGetResolution(nDevId, nChannel, data->u32Node, &data->u32image_width, &data->u32image_height, &data->u32PixelDepth);

    return (ret == 0) ? MS_CAM_SUCCESS : MS_CAM_ERR_NOT_SUPPORT;
}

s32 MS_CAM_EnableIspOutImage(u32 nDevId, u32 nChannel, MS_CAM_ISP_OUT_IMAGE *data)
{
    s32 ret;

    if ((data->u64physical_address == 0) || (data->u32image_width == 0) || (data->u32image_height == 0))
        return MS_CAM_ERR_NULL_PTR;

    CameraOS_MutexUnlock(nDevId);

    CamOsPrintf("[%s] node = %d, enable = %d\n", __FUNCTION__, data->u32Node, data->u32enable);

    if (data->u32enable && ((data->u32Node == 0) || (data->u32Node == 2)))
    {
        MS_CAM_CAPTURE_RAW_IMAGE tTempCapRawImage;

        tTempCapRawImage.u32Pipe = 0;
        tTempCapRawImage.u64RawPhysicalAddress = data->u64physical_address;
        ret = MS_CAM_CaptureRawImage(nDevId, nChannel, &tTempCapRawImage);
    }
    else
        ret = CameraISP_ImageStoreEnable(nDevId, nChannel, data->u32enable, data->u64physical_address, data->u32image_width, data->u32image_height, data->u32Node);

    CameraOS_MutexLock(nDevId);

    return ret;
}

inline s32 MS_CAM_GetIspOutImageCount(u32 nDevId, u32 nChannel, MS_U32 *data)
{
    s32 ret;

    ret = CameraISP_ImageStoreGetCounter(nDevId, nChannel, data);

    return ret;
}

s32 MS_CAM_CaptureHdrRawImage(u32 nDevId, u32 nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage)
{
    s32 ret;

    if ((tHdrRawImage->u64HdrRawPhysicalAddress == 0) || (tHdrRawImage->u32HdrRawImageWidth == 0) || (tHdrRawImage->u32HdrRawImageHeight == 0))
        return MS_CAM_ERR_NULL_PTR;

    CamOsPrintf("[%s] node = %d, enable = %d\n", __FUNCTION__, tHdrRawImage->u32HdrRawNode, tHdrRawImage->u32HdrRawEnable);

    if (tHdrRawImage->u32HdrRawEnable)
    {
        MS_CAM_CAPTURE_RAW_IMAGE tTempCapRawImage;

        tTempCapRawImage.u32Pipe = 1;
        tTempCapRawImage.u64RawPhysicalAddress = tHdrRawImage->u64HdrRawPhysicalAddress;
        CamOsPrintf("[%s] MIU=0x%llx, w=%d, h=%d, d=%d\n", __FUNCTION__, tTempCapRawImage.u64RawPhysicalAddress, tHdrRawImage->u32HdrRawImageWidth, tHdrRawImage->u32HdrRawImageHeight, tHdrRawImage->u32HdrRawPixelDepth);
        ret = MS_CAM_CaptureRawImage(nDevId, nChannel, &tTempCapRawImage);
    }
    else
        ret = CameraIsp_CaptureHdrPipeRawImage(nDevId, nChannel, 0, tHdrRawImage->u64HdrRawPhysicalAddress, tHdrRawImage->u32HdrRawImageWidth, tHdrRawImage->u32HdrRawImageHeight, tHdrRawImage->u32HdrRawPixelDepth);

    return ret;
}

s32 MS_CAM_CaptureRawImage(u32 nDevId, u32 nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage)
{
    s32 ret;

    if ((ptCapRawImage == NULL) || (ptCapRawImage->u64RawPhysicalAddress == 0))
        return MS_CAM_ERR_NULL_PTR;

    CamOsPrintf("[%s] Ch=%d, pipe=%d\n", __FUNCTION__, nChannel, ptCapRawImage->u32Pipe);

    ret = CameraIsp_CaptureRawImage(nDevId, nChannel, ptCapRawImage->u32Pipe, ptCapRawImage->u64RawPhysicalAddress);

    return ret;
}

static IspCmdFilter_t gCmdFilter;

s32 MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter)
{
    gCmdFilter = *pCmdFilter;

    return MS_CAM_SUCCESS;
}

inline s32 MS_CAM_EarlyCameraOpen_IsValidCmd(u32 nCtlID)
{
    s32 nRet = 5;

    if ((nCtlID >= ID_API_ISP_IQ_BASE && nCtlID <= ID_API_ISP_AF_END) || (nCtlID >= ID_API_CALIBRATION_20_BASE && nCtlID <= ID_API_PLUGIN_END) || (nCtlID >= ID_API_DEBUG_LEVEL_BASE && nCtlID <= ID_API_DEBUG_LEVEL_END))
    {
        nRet = MS_CAM_SUCCESS;
    }
    else
    {
        switch (nCtlID)
        {
            case ID_API_CUS_AE_GET_INIT_STATUS:
            case ID_API_CUS_3A_ENABLE:
            case ID_API_CUS_AWB_GET_CUR_STATUS:
            case ID_API_CUS_I2C_ACCESS:
            case ID_API_CUS_AF_GET_CUR_STATUS:
            case ID_API_CUS_INJECT3A_ENABLE:
                nRet = MS_CAM_SUCCESS;
                break;
            default:
                break;
        }
    }

    return nRet;
}

#define ISPMID_API_SIZE_ERR(name, correct, input) \
    ISPMID_ERR("[ERROR - ISP API " name "] Structure size not match (correct,input) = (%5d,%5d)\n", correct, input)

s32 MS_CAM_IspApiSet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    s32 ret = MS_CAM_SUCCESS;
    IspuData_u *pApiData = (IspuData_u *)pData;
    AeHandle hAe;
    AwbHandle hAwb;
    AfHandle hAf = NULL;
    IqCfgHandle hIq;

    if (gCmdFilter.fpIspApiSet)
    {
        int _nRet = gCmdFilter.fpIspApiSet(nChannel, nCtlID, nSize, pData);

        if (_nRet != MS_CAM_ERR_UNKNOWN_ID)
            return _nRet;
    }

    if (nCtlID == ID_API_CUS_3A_ENABLE)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize != sizeof(Cus3AEnable_t))
        {
            ISPMID_API_SIZE_ERR("GET CUS_3A_ENABLE", sizeof(Cus3AEnable_t), nSize);
            ret = MS_CAM_ERR_SIZE_MISMATCH;
        }
        else
            ret = MS_CAM_ISP_SetCus3AEnable(nDevId, nChannel, &pApiData->stCus3AEnable);
        CameraOS_MutexUnlock(nDevId);
        return ret;
    }

    if (nCtlID == ID_API_CUS_INJECT3A_ENABLE)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize != sizeof(CusInject3AEnable_t))
        {
            ISPMID_ERR("[ERROR - ISP AP SET CUS INJECT3A ENABLE] Structure size not match (correct,input) = (%5d,%5d)\n", sizeof(CusInject3AEnable_t), nSize);
            ret = 14;
        }
        else
            ret = MS_CAM_ISP_SetInject3AEnable(nDevId, nChannel, &pApiData->stCusInject3AEnable);
        CameraOS_MutexUnlock(nDevId);
        return ret;
    }

    CameraOS_MutexLock(nDevId);

    if (g_tIspMidHandler[nDevId].pChData[nChannel] == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_FAIL;
    }

    hAe = g_tIspMidHandler[nDevId].pChData[nChannel]->tAe.hAe;
    hAwb = g_tIspMidHandler[nDevId].pChData[nChannel]->tAwb.hAwb;
    hIq = g_tIspMidHandler[nDevId].pChData[nChannel]->tIq[g_tIspMidHandler[nDevId].pChData[nChannel]->ntIq_active_index].hIq;

    if ((nCtlID >= ID_API_ISP_AE_BASE && nCtlID <= ID_API_ISP_AE_END) && hAe == NULL)
    {
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_FAIL;
    }
    else if ((nCtlID >= ID_API_ISP_AWB_BASE && nCtlID <= ID_API_ISP_AWB_END) && hAwb == NULL)
    {
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_FAIL;
    }

    if (hIq == NULL)
    {
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_FAIL;
    }

    if (!g_tIspMidHandler[nDevId].pChData[nChannel]->bChEnabled && MS_CAM_EarlyCameraOpen_IsValidCmd(nCtlID))
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] Cmd ID(%d) is invalid in early CameraOpen\n", __FUNCTION__, nDevId, nChannel, nCtlID);
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_NOT_SUPPORT;
    }

    if ((nCtlID >= ID_API_ISP_IQ_BASE && nCtlID <= ID_API_ISP_AF_END) || (nCtlID >= ID_API_CALIBRATION_20_BASE && nCtlID <= ID_API_PLUGIN_END))
    {
        if (!(g_nIspSkipFuncFlag & ISP_SKIP_FUNC_ALGO_API))
            ret = DrvAlgo_IF_ApiSet(nCtlID, hAe, hAwb, hAf, hIq, nSize, pData);
    }
    else
    {
        switch (nCtlID)
        {
            case ID_API_CUS_AE_SET_PARAM:
                if (nSize != sizeof(CusAEResult_t))
                {
                    ISPMID_API_SIZE_ERR("GET CUS_AE_SET_PARAM", sizeof(CusAEResult_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_SetAeParam(nDevId, nChannel, &pApiData->stCusAEResult);
                break;
            case ID_API_CUS_AWB_SET_PARAM:
                if (nSize != sizeof(CusAWBResult_t))
                {
                    ISPMID_API_SIZE_ERR("GET CUS_AWB_SET_PARAM", sizeof(CusAWBResult_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_SetAwbParam(nDevId, nChannel, &pApiData->stCusAWBResult);
                break;
            case ID_API_CUS_AE_WINDOW_BLOCK_NUMBER:
                if (nSize != sizeof(MS_CAM_AE_WIN_BLOCK_NUM))
                {
                    ISPMID_API_SIZE_ERR("SET AE_WINDOW_BLOCK_NUMBER", sizeof(MS_CAM_AE_WIN_BLOCK_NUM), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_SetAEWindowBlockNumber(nDevId, nChannel, pApiData->stAeWinBlockNum);
                break;
            case ID_API_CUS_AWB_SAMPLING:
                if (nSize != sizeof(MS_AWB_Sample_t))
                {
                    ISPMID_API_SIZE_ERR("SET AWB_SAMPLING", sizeof(MS_AWB_Sample_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_SetAWBSampling(nDevId, nChannel, &pApiData->stAwbSample);
                break;
            case ID_API_CUS_AF_WINDOW:
                if (nSize != sizeof(MS_CAM_AF_WINDOW_TYPE_t))
                {
                    ISPMID_API_SIZE_ERR("SET AF_WINDOW", sizeof(MS_CAM_AF_WINDOW_TYPE_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SetAFWindow(nDevId, nChannel, &pApiData->tAFWindow);
                break;
            case ID_API_CUS_AF_FILTER:
                if (nSize != sizeof(IspAfFilterAttr_t))
                {
                    ISPMID_API_SIZE_ERR("SET AF_FILTER", sizeof(IspAfFilterAttr_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SetAFFilter(nDevId, nChannel, &pApiData->tAfFilter);
                break;
            case ID_API_CUS_AF_FILTER_SQUARE:
                if (nSize != sizeof(IspAfFilterSq_t))
                {
                    ISPMID_API_SIZE_ERR("SET AF_FILTER_SQ", sizeof(IspAfFilterSq_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraSetAFFilterSq(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AE_HISTOGRAM_WINDOW:
                if (nSize != sizeof(MS_CAM_AE_HIST_WIN))
                {
                    ISPMID_API_SIZE_ERR("SET AE_HISTOGRAM_WINDOW", sizeof(MS_CAM_AE_HIST_WIN), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_SetHistogramWindow(nDevId, nChannel, &pApiData->stAeHistWin);
                break;
            case ID_API_CUS_CAPTURE_HDR_RAW_IMAGE:
                if (nSize != sizeof(MS_CAM_HDR_RAW_IMAGE))
                {
                    ISPMID_API_SIZE_ERR("SET HDR RAW IMAGE", sizeof(MS_CAM_HDR_RAW_IMAGE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_CaptureHdrRawImage(nDevId, nChannel, &pApiData->tHdrRawImage);
                break;
            case ID_API_CUS_I2C_ACCESS:
                if (nSize != sizeof(CusSensorI2cParam))
                {
                    ISPMID_API_SIZE_ERR("ID_API_CUS_I2C_ACCESS", sizeof(CusSensorI2cParam), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_WriteSensorData(nDevId, nChannel, &pApiData->stSensorI2cParam);
                break;
            case ID_API_CUS_AF_SET_PARAM:
                if (nSize != sizeof(CusAfResult_t))
                {
                    ISPMID_API_SIZE_ERR("ID_API_CUS_AF_SET_PARAM", sizeof(CusAfResult_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_SetAfParam(nDevId, nChannel, &pApiData->stCusAfResult);
                break;
            case ID_API_CUS_AE_CROP_SIZE:
                if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                {
                    ISPMID_API_SIZE_ERR("SET AE_CROP_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_SetAEWindowBlockRange(nDevId, nChannel, &pApiData->stAeCropSize);
                break;
            case ID_API_CUS_AWB_CROP_SIZE:
                if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                {
                    ISPMID_API_SIZE_ERR("SET AWB_CROP_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_SetAWBWindowBlockRange(nDevId, nChannel, &pApiData->stAwbCropSize);
                break;
            case ID_API_CUS_AF_YPARAM:
                if (nSize != sizeof(MS_CAM_AF_YPARAM))
                {
                    ISPMID_API_SIZE_ERR("SET AF_YPARAM", sizeof(MS_CAM_AF_YPARAM), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SetAF_YParam(nDevId, nChannel, &pApiData->tAfYParam);
                break;
            case ID_API_CUS_AF_SOURCE:
                if (nSize != sizeof(MS_CAM_AF_SOURCE_e))
                {
                    ISPMID_API_SIZE_ERR("SET AF_SOURCE", sizeof(MS_CAM_AF_SOURCE_e), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SetAF_Source(nDevId, nChannel, &pApiData->tAfSource);
                break;
            case ID_API_CUS_AF_PRE_FILTER:
                if (nSize != sizeof(IspAfPreFilter_t))
                {
                    ISPMID_API_SIZE_ERR("SET IspAfPreFilter_t", sizeof(IspAfPreFilter_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraSetAFPreFilter(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_YMAP:
                if (nSize != sizeof(IspAfYMap_t))
                {
                    ISPMID_API_SIZE_ERR("SET IspAfYMap_t", sizeof(IspAfYMap_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraSetAFYMap(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_LDG:
                if (nSize != sizeof(IspAfLdg_t))
                {
                    ISPMID_API_SIZE_ERR("SET IspAfLdg_t", sizeof(IspAfLdg_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraSetAFLdg(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_BNR:
                if (nSize != sizeof(IspAfBnr_t))
                {
                    ISPMID_API_SIZE_ERR("SET IspAfBnr_t", sizeof(IspAfBnr_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraSetAFBNR(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_PEAK_MODE:
                if (nSize != sizeof(IspAfPeakMode_t))
                {
                    ISPMID_API_SIZE_ERR("SET IspAfPeakMode_t", sizeof(IspAfPeakMode_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraSetAFPeakMode(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_G_MODE:
                if (nSize != sizeof(IspAfGMode_t))
                {
                    ISPMID_API_SIZE_ERR("SET IspAfGMode_t", sizeof(IspAfGMode_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraSetAFGMode(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_FIR_FILTER:
                if (nSize != sizeof(IspAfFirFilter_t))
                {
                    ISPMID_API_SIZE_ERR("SET IspAfFirFilter_t", sizeof(IspAfFirFilter_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraSetAFFirFilter(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AE_SOURCE:
                if (nSize != sizeof(MS_CAM_AE_SOURCE_e))
                {
                    ISPMID_API_SIZE_ERR("SET AE_SOURCE", sizeof(MS_CAM_AE_SOURCE_e), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SetAE_Source(nDevId, nChannel, &pApiData->tAeSource);
                break;
            case ID_API_CUS_AWB_SOURCE:
                if (nSize != sizeof(MS_CAM_AWB_SOURCE_SE_LE_t))
                {
                    ISPMID_API_SIZE_ERR("SET AWB_SOURCE", sizeof(MS_CAM_AWB_SOURCE_SE_LE_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SetAWB_Source(nDevId, nChannel, &pApiData->tAwbSource);
                break;
            case ID_API_ISP_DeBugLevel_AE:
            {
                AeInfo_t *pAe = &g_tIspMidHandler[nDevId].pChData[nChannel]->tAe;

                if (pAe == NULL)
                {
                    ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                    ret = MS_CAM_ERR_FAIL;
                }
                else
                {
                    pAe->tAeDbg.AE_DEBUG_LEVEL = pApiData->s32AEDebugLev;
                    ret = MS_CAM_SUCCESS;
                }
            }
            break;
            case ID_API_ISP_DeBugLevel_AWB:
            {
                AwbInfo_t *pAwb = &g_tIspMidHandler[nDevId].pChData[nChannel]->tAwb;

                if (pAwb == NULL)
                {
                    ISPMID_ERR("[%s] - [Warning] AwbInfo_t is equal empty pointer.\n", __FUNCTION__);
                    ret = MS_CAM_ERR_FAIL;
                }
                else
                {
                    pAwb->tAwbDbg.AWB_DEBUG_LEVEL = pApiData->s32AWBDebugLev;
                    ret = MS_CAM_SUCCESS;
                }
            }
            break;
            case ID_API_ISP_DeBugLevel_AWB_PERIOD:
                g_tIspMidHandler[nDevId].pChData[nChannel]->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames = pApiData->s32AwbPerFrames;
                if (g_tIspMidHandler[nDevId].pChData[nChannel]->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames > 100)
                    g_tIspMidHandler[nDevId].pChData[nChannel]->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames = 100;
                break;
            case ID_API_ISP_DeBugLevel_AF:
            {
                AfInfo_t *pAf = &g_tIspMidHandler[nDevId].pChData[nChannel]->tAf;

                if (pAf == NULL)
                {
                    ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                    pAf->tAfDbg.AF_DEBUG_LEVEL = 0;
                }
                pAf->tAfDbg.AF_DEBUG_LEVEL = pApiData->s32AFDebugLev;
            }
            break;
            default:
                ret = MS_CAM_ERR_UNKNOWN_ID;
                ISPMID_ERR("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n", nCtlID);
                break;
        }
    }

    CameraOS_MutexUnlock(nDevId);

    return ret;
}

s32 MS_CAM_IspApiGet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    s32 ret = MS_CAM_SUCCESS;
    IspuData_u *pApiData = (IspuData_u *)pData;
    AeHandle hAe;
    AwbHandle hAwb;
    AfHandle hAf = NULL;
    IqCfgHandle hIq;

    if (gCmdFilter.fpIspApiGet)
    {
        int _nRet = gCmdFilter.fpIspApiGet(nChannel, nCtlID, nSize, pData);

        if (_nRet != MS_CAM_ERR_UNKNOWN_ID)
            return _nRet;
    }

    if (nCtlID == ID_API_COMMON_ISPROOT)
    {
        CameraOS_MutexLock(nDevId);
        if (nSize != sizeof(MS_CAM_ISP_ROOT_PATH_T))
        {
            ISPMID_API_SIZE_ERR("ID_API_COMMON_ISPROOT", sizeof(MS_CAM_ISP_ROOT_PATH_T), nSize);
            ret = MS_CAM_ERR_SIZE_MISMATCH;
        }
        else
            ret = MS_CAM_GetIspRoot(nChannel, (char *)&pApiData->stIspRoot, sizeof(MS_CAM_ISP_ROOT_PATH_T));
        CameraOS_MutexUnlock(nDevId);
        return ret;
    }

    CameraOS_MutexLock(nDevId);

    if (g_tIspMidHandler[nDevId].pChData[nChannel] == NULL)
    {
        if (nCtlID != ID_API_ISP_IQ_PARAM_INIT_STATUS)
            ISPMID_ERR("[%s][ERROR - ISP [%d] channel [%d] have NOT been created.\n", __FUNCTION__, nDevId, nChannel);
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_FAIL;
    }

    hAe = g_tIspMidHandler[nDevId].pChData[nChannel]->tAe.hAe;
    hAwb = g_tIspMidHandler[nDevId].pChData[nChannel]->tAwb.hAwb;
    hIq = g_tIspMidHandler[nDevId].pChData[nChannel]->tIq[g_tIspMidHandler[nDevId].pChData[nChannel]->ntIq_active_index].hIq;

    if ((nCtlID >= ID_API_ISP_AE_BASE && nCtlID <= ID_API_ISP_AE_END) && hAe == NULL)
    {
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_FAIL;
    }
    else if ((nCtlID >= ID_API_ISP_AWB_BASE && nCtlID <= ID_API_ISP_AWB_END) && hAwb == NULL)
    {
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_FAIL;
    }

    if (hIq == NULL)
    {
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_FAIL;
    }

    if (!g_tIspMidHandler[nDevId].pChData[nChannel]->bChEnabled && MS_CAM_EarlyCameraOpen_IsValidCmd(nCtlID))
    {
        ISPMID_ERR("[%s][ERROR - ISP[%d] channel [%d] Cmd ID(%d) is invalid in early CameraOpen\n", __FUNCTION__, nDevId, nChannel, nCtlID);
        CameraOS_MutexUnlock(nDevId);
        return MS_CAM_ERR_NOT_SUPPORT;
    }

    if ((nCtlID >= ID_API_ISP_IQ_BASE && nCtlID <= ID_API_ISP_AF_END) || (nCtlID >= ID_API_CALIBRATION_20_BASE && nCtlID <= ID_API_PLUGIN_END))
    {
        DrvAlgo_IF_ApiGet(nCtlID, hAe, hAwb, hAf, hIq, nSize, pData);
        ret = MS_CAM_SUCCESS;
    }
    else
    {
        switch (nCtlID)
        {
            case ID_API_CUS_AE_HW_AVG_STATS:
                if (nSize != sizeof(ISP_AE_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_AVG_STATS", sizeof(ISP_AE_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAeHwAvgStats(nDevId, nChannel, &pApiData->stAeHwAvgStats);
                break;
            case ID_API_CUS_AE_HW_HISTO_0_STATS:
                if (nSize != sizeof(ISP_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_HISTO_0_STATS", sizeof(ISP_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetHistoHwStats(nDevId, nChannel, &pApiData->stHistoHwStats, 0);
                break;
            case ID_API_CUS_AE_HW_HISTO_1_STATS:
                if (nSize != sizeof(ISP_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_HISTO_1_STATS", sizeof(ISP_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetHistoHwStats(nDevId, nChannel, &pApiData->stHistoHwStats, 1);
                break;
            case ID_API_CUS_AE_GET_INIT_STATUS:
                if (nSize != sizeof(CusAEInitParam_t))
                {
                    ISPMID_API_SIZE_ERR("GET ID_API_CUS_AE_GET_INIT_STATUS", sizeof(CusAEInitParam_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAeInitStatus(nDevId, nChannel, (CusAeInitParam_t *)&pApiData->stCusAEInitParam);
                break;
            case ID_API_CUS_AE_GET_CUR_STATUS:
                if (nSize != sizeof(CusAEInfo_t))
                {
                    ISPMID_API_SIZE_ERR("GET CUS_AE_GET_CUR_STATUS", sizeof(CusAEInfo_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAeStatus(nDevId, nChannel, &pApiData->stCusAEInfo);
                break;
            case ID_API_CUS_AWB_HW_AVG_STATS:
                if (nSize != sizeof(ISP_AWB_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AWB_HW_AVG_STATS", sizeof(ISP_AWB_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAwbHwAvgStats(nDevId, nChannel, &pApiData->stAwbHWStats);
                break;
            case ID_API_CUS_AWB_GET_CUR_STATUS:
                if (nSize != sizeof(CusAWBInfo_t))
                {
                    ISPMID_API_SIZE_ERR("GET CUS_AWB_GET_CUR_STATUS", sizeof(CusAWBInfo_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAwbStatus(nDevId, nChannel, &pApiData->stCusAWBInfo);
                break;
            case ID_API_CUS_AE_WINDOW_BLOCK_NUMBER:
                if (nSize != sizeof(MS_CAM_AE_WIN_BLOCK_NUM))
                {
                    ISPMID_API_SIZE_ERR("GET AE_WINDOW_BLOCK_NUMBER", sizeof(MS_CAM_AE_WIN_BLOCK_NUM), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAEWindowBlockNumber(nChannel, &pApiData->stAeWinBlockNum);
                break;
            case ID_API_CUS_AWB_SAMPLING:
                if (nSize != sizeof(MS_AWB_Sample_t))
                {
                    ISPMID_API_SIZE_ERR("GET AWB_SAMPLING", sizeof(MS_AWB_Sample_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAWBSampling(nDevId, nChannel, &pApiData->stAwbSample);
                break;
            case ID_API_CUS_AF_STATS:
                if (nSize != sizeof(ISP_AF_HW_STATSISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AF_QUERY_FOCUS_INFO", sizeof(ISP_AF_HW_STATSISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAfHwStats(nDevId, nChannel, (ISP_AF_HW_STATSISTICS_t *)&pApiData->tAfInfo);
                break;
            case ID_API_CUS_AF_WINDOW:
                if (nSize != sizeof(MS_CAM_AF_WINDOW_TYPE_t))
                {
                    ISPMID_API_SIZE_ERR("GET AF_WINDOW", sizeof(MS_CAM_AF_WINDOW_TYPE_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAFWindow(nDevId, nChannel, &pApiData->tAFWindow);
                break;
            case ID_API_CUS_AF_FILTER:
                if (nSize != sizeof(IspAfFilterAttr_t))
                {
                    ISPMID_API_SIZE_ERR("GET AF_FILTER", sizeof(IspAfFilterAttr_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAFFilter(nDevId, nChannel, &pApiData->tAfFilter);
                break;
            case ID_API_CUS_AF_FILTER_SQUARE:
                if (nSize != sizeof(IspAfFilterSq_t))
                {
                    ISPMID_API_SIZE_ERR("GET AF_FILTER_SQ", sizeof(IspAfFilterSq_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFFilterSq(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AE_HISTOGRAM_WINDOW:
                if (nSize != sizeof(MS_CAM_AE_HIST_WIN))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HISTOGRAM_WINDOW", sizeof(MS_CAM_AE_HIST_WIN), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetHistogramWindow(nDevId, nChannel, &pApiData->stAeHistWin);
                break;
            case ID_API_CUS_GET_IMAGE_RESOLUTION:
                if (nSize != sizeof(MS_CAM_IMAGE_RESOLUTION))
                {
                    ISPMID_API_SIZE_ERR("SET AF_MDOE", sizeof(MS_CAM_IMAGE_RESOLUTION), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetImageResolution(nDevId, nChannel, &pApiData->tImageResolution);
                break;
            case ID_API_CUS_ENABLE_ISP_OUT_IMAGE:
                if (nSize != sizeof(MS_CAM_ISP_OUT_IMAGE))
                {
                    ISPMID_API_SIZE_ERR("GET ISP_OUT", sizeof(MS_CAM_ISP_OUT_IMAGE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_EnableIspOutImage(nDevId, nChannel, &pApiData->tISPOutImage);
                break;
            case ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT:
                if (nSize != sizeof(MS_U32))
                {
                    ISPMID_API_SIZE_ERR("SET AF_MDOE", sizeof(MS_U32), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetIspOutImageCount(nDevId, nChannel, &pApiData->uISPOutImageCount);
                break;
            case ID_API_CUS_FRAME_META_INFO:
                if (nSize != sizeof(MS_CAM_ISP_FRAME_META_INFO_T))
                {
                    ISPMID_API_SIZE_ERR("ID_API_CUS_FRAME_META_INFO", sizeof(MS_CAM_ISP_FRAME_META_INFO_T), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetFrameMetaInfo(nDevId, nChannel, &pApiData->stFrameMetaInfo);
                break;
            case ID_API_CUS_I2C_ACCESS:
                if (nSize != sizeof(CusSensorI2cParam))
                {
                    ISPMID_API_SIZE_ERR("ID_API_CUS_I2C_ACCESS", sizeof(CusSensorI2cParam), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_ReadSensorData(nDevId, nChannel, &pApiData->stSensorI2cParam);
                break;
            case ID_API_CUS_AWB_HW_AVG_STATS_SHORT:
                if (nSize != sizeof(ISP_AWB_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AWB_HW_AVG_STATS", sizeof(ISP_AWB_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAwbHwAvgStatsShort(nDevId, nChannel, &pApiData->stAwbHWStats);
                break;
            case ID_API_CUS_CAPTURE_RAW_IMAGE:
                if (nSize != sizeof(MS_CAM_CAPTURE_RAW_IMAGE))
                {
                    ISPMID_API_SIZE_ERR("GET CAPTURE_RAW_IMAGE", sizeof(MS_CAM_CAPTURE_RAW_IMAGE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_CaptureRawImage(nDevId, nChannel, &pApiData->tCaptureRawImage);
                break;
            case ID_API_CUS_AE_HW_RGBIR_HISTO_STATS:
                if (nSize != sizeof(ISP_RGBIR_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_RGBIR_HISTO_STATS", sizeof(ISP_RGBIR_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetRgbIrHistoHwStats(nDevId, nChannel, &pApiData->stRgbIrHistoHwStats);
                break;
            case ID_API_CUS_AF_GET_CUR_STATUS:
                if (nSize != sizeof(CusAFInfo_t))
                {
                    ISPMID_API_SIZE_ERR("ID_API_CUS_AF_GET_CUR_STATIS", sizeof(CusAFInfo_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAfStatus(nDevId, nChannel, &pApiData->stCusAFInfo);
                break;
            case ID_API_CUS_AE_CROP_SIZE:
                if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                {
                    ISPMID_API_SIZE_ERR("GET AE_CROP_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SUCCESS;
                break;
            case ID_API_CUS_AWB_CROP_SIZE:
                if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                {
                    ISPMID_API_SIZE_ERR("GET AWB_CROP_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SUCCESS;
                break;
            case ID_API_CUS_AF_YPARAM:
                if (nSize != sizeof(MS_CAM_AF_YPARAM))
                {
                    ISPMID_API_SIZE_ERR("SET AF_MDOE", sizeof(MS_CAM_AF_YPARAM), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAF_YParam(nDevId, nChannel, &pApiData->tAfYParam);
                break;
            case ID_API_CUS_AF_SOURCE:
                if (nSize != sizeof(MS_CAM_AF_SOURCE_e))
                {
                    ISPMID_API_SIZE_ERR("GET AF_SOURCE", sizeof(MS_CAM_AF_SOURCE_e), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAF_Source(nDevId, nChannel, &pApiData->tAfSource);
                break;
            case ID_API_CUS_AF_PRE_FILTER:
                if (nSize != sizeof(IspAfPreFilter_t))
                {
                    ISPMID_API_SIZE_ERR("GET IspAfPreFilter_t", sizeof(IspAfPreFilter_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFPreFilter(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_YMAP:
                if (nSize != sizeof(IspAfYMap_t))
                {
                    ISPMID_API_SIZE_ERR("GET IspAfYMap_t", sizeof(IspAfYMap_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFYMap(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_LDG:
                if (nSize != sizeof(IspAfLdg_t))
                {
                    ISPMID_API_SIZE_ERR("GET IspAfLdg_t", sizeof(IspAfLdg_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFLdg(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_BNR:
                if (nSize != sizeof(IspAfBnr_t))
                {
                    ISPMID_API_SIZE_ERR("GET IspAfBnr_t", sizeof(IspAfBnr_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFBNR(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_PEAK_MODE:
                if (nSize != sizeof(IspAfPeakMode_t))
                {
                    ISPMID_API_SIZE_ERR("GET IspAfPeakMode_t", sizeof(IspAfPeakMode_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFPeakMode(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AE_HW_SHORT_HISTO_0_STATS:
                if (nSize != sizeof(ISP_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_SHORT_HISTO_0_STATS", sizeof(ISP_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetHistoHwStats(nDevId, nChannel, &pApiData->stHistoHwStats, 2);
                break;
            case ID_API_CUS_AE_HW_SHORT_HISTO_1_STATS:
                if (nSize != sizeof(ISP_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_SHORT_HISTO_1_STATS", sizeof(ISP_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_SUCCESS;
                break;
            case ID_API_CUS_AE_HW_YUV_HISTO_STATS:
                if (nSize != sizeof(ISP_VIP_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_VIP_HISTO_STATS", sizeof(ISP_VIP_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetVipHistoHwStats(nDevId, nChannel, &pApiData->stVipHistoHwStats);
                break;
            case ID_API_CUS_AF_WINDOW_PIEXL_COUNT:
                if (nSize != sizeof(MS_CAM_AF_WIN_PX_CNT_TYPE_t))
                {
                    ISPMID_API_SIZE_ERR("GET AF_WINDOW PIXEL COUNT", sizeof(MS_CAM_AF_WIN_PX_CNT_TYPE_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAfWinPixelCount(nDevId, nChannel, &pApiData->tAFWindowPixelCount);
                break;
            case ID_API_CUS_AF_G_MODE:
                if (nSize != sizeof(IspAfGMode_t))
                {
                    ISPMID_API_SIZE_ERR("GET IspAfGMode_t", sizeof(IspAfGMode_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFGMode(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_AF_FIR_FILTER:
                if (nSize != sizeof(IspAfFirFilter_t))
                {
                    ISPMID_API_SIZE_ERR("GET IspAfFirFilter_t", sizeof(IspAfFirFilter_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFFirFilter(nDevId, nChannel, pData);
                break;
            case ID_API_CUS_GET_INPUT_SIZE:
                if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                {
                    ISPMID_API_SIZE_ERR("GET INPUT_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetInputSize(nDevId, nChannel, &pApiData->stInputSize);
                break;
            case ID_API_CUS_AE_SOURCE:
                if (nSize != sizeof(MS_CAM_AE_SOURCE_e))
                {
                    ISPMID_API_SIZE_ERR("GET AE_SOURCE", sizeof(MS_CAM_AE_SOURCE_e), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAE_Source(nDevId, nChannel, &pApiData->tAeSource);
                break;
            case ID_API_CUS_AWB_SOURCE:
                if (nSize != sizeof(MS_CAM_AWB_SOURCE_SE_LE_t))
                {
                    ISPMID_API_SIZE_ERR("GET AWB_SOURCE", sizeof(MS_CAM_AWB_SOURCE_SE_LE_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAWB_Source(nDevId, nChannel, &pApiData->tAwbSource);
                break;
            case ID_API_ISP_DeBugLevel_AE:
            {
                AeInfo_t *pAe = &g_tIspMidHandler[nDevId].pChData[nChannel]->tAe;

                if (pAe == NULL)
                {
                    ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                    ret = MS_CAM_ERR_FAIL;
                }
                else
                {
                    pApiData->s32AEDebugLev = pAe->tAeDbg.AE_DEBUG_LEVEL;
                    ret = MS_CAM_SUCCESS;
                }
            }
            break;
            case ID_API_ISP_DeBugLevel_AWB:
            {
                AwbInfo_t *pAwb = &g_tIspMidHandler[nDevId].pChData[nChannel]->tAwb;

                if (pAwb == NULL)
                {
                    ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                    ret = MS_CAM_ERR_FAIL;
                }
                else
                {
                    pApiData->s32AWBDebugLev = pAwb->tAwbDbg.AWB_DEBUG_LEVEL;
                    ret = MS_CAM_SUCCESS;
                }
            }
            break;
            case ID_API_ISP_DeBugLevel_AWB_PERIOD:
                pApiData->s32AwbPerFrames = g_tIspMidHandler[nDevId].pChData[nChannel]->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames;
                break;
            case ID_API_ISP_DeBugLevel_AF:
            {
                AfInfo_t *pAf = &g_tIspMidHandler[nDevId].pChData[nChannel]->tAf;

                if (pAf == NULL)
                {
                    ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                    pApiData->s32AFDebugLev = 0;
                }
                pApiData->s32AFDebugLev = pAf->tAfDbg.AF_DEBUG_LEVEL;
            }
            break;
            default:
                ret = MS_CAM_ERR_UNKNOWN_ID;
                ISPMID_ERR("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
                break;
        }
    }

    CameraOS_MutexUnlock(nDevId);

    return ret;
}

CamOsMutex_t gtLoadBinLock;

int DrvAlgoLoadFlashApiBin(unsigned int bIsDayNightMode)
{
    return 0;
}

void *DrvAlgoGetIqBinBufPtr(unsigned int nIndex)
{
    return NULL;
}
