#include "../../pub/libcamera_error_code.h"
#include "../../pub/ispmid_api_id.h"
#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/hal/infinity6e/inc/camalgo/iq_apiset.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../../ispalgo/hal/infinity6e/pub/mi_isp_iq_datatype.h"
#include "../../pub/libcamera_io.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr2.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr3.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr4.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_3dnr5.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_af.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_af1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_alsc.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_bnr.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_bpfc.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_ci.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_ct_spk.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_decomp.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_dpc.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gain0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gain1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gnr0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_gnr1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_hdr.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_log.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_lsc.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_pxl0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_pxl1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_rgbir.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_shp.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_sta.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_wdr0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_wdr1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee0.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee1.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yee2.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp_yuv.h"
#include "../../../isp/hal/infinity6e/pub/infinity6e_reg_isp0.h"
#include "../../../isp/hal/infinity6e/pub/hal_isp_af.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/hal/infinity6e/pub/hal_isp.h"
#include "../../../isp/hal/infinity6e/pub/hal_isp_shadow.h"
#include "../../../mload/hal/infinity6e/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../../ispalgo/hal/infinity6e/inc/common/dbg_id.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../inc/isp_utility.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/libcamera_private.h"
#include "../../../ispalgo/hal/infinity6e/inc/camalgo/iq_struct.h"
#include "../../../ispalgo/hal/infinity6e/inc/camalgo/iq_regset.h"
#include "../../../ispalgo/drv/inc/camalgo/drv_cam_autowhitebalance.h"
#include "../../../ispalgo/drv/inc/camalgo/drv_cam_autoexposure.h"

int CameraGetAeStats(int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int CameraGetAwbStats(int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int CameraGetHistoStats(int nCh, int nHistoSel, unsigned int nBufSize, u16 *pHisto);
int CameraGetRgbIrHistoStats(int nCh, unsigned int nBufSize, u16 *pHisto);
int CameraGetAfStats(int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num);
int CameraSetAeWinBlock(int nCh, u32 nBlkNumX, u32 nBlkNumY);
int CameraSetAeWinBlockRange(int nCh, RECT_t *pstRect);
int CameraSetAwbWinBlock(int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio);
int CameraGetAwbWinBlock(int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio);
int CameraSetAwbWinBlockRange(int nCh, RECT_t *pstRect);
int CameraSetHistoWins(int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraGetHistoWins(int nCh, MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraSetAF_ROI_Mode(int nCh, MS_CAM_AF_ROI_MODE *pROI_data);
int CameraGetAF_ROI_Mode(int nCh, MS_CAM_AF_ROI_MODE *pROI_data);
int CameraSetAF_YParam(int nCh, MS_CAM_AF_YPARAM *pdata);
int CameraGetAF_YParam(int nCh, MS_CAM_AF_YPARAM *pdata);
int CameraSetAF_Source(int nCh, MS_CAM_AF_SOURCE_e *pdata);
int CameraGetAF_Source(int nCh, MS_CAM_AF_SOURCE_e *pdata);
int CameraSetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, u8 Win_id);
int CameraGetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, u8 Win_id);
int CameraSetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int CameraGetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int CameraSetAFFilterSq(int nCh, const void *data);
int CameraGetAFFilterSq(int nCh, void *data);
int CameraSetAFPreFilter(int nCh, const void *data);
int CameraGetAFPreFilter(int nCh, void *data);
int CameraSetAFYMap(int nCh, const void *data);
int CameraGetAFYMap(int nCh, void *data);
int CameraSetAFLdg(int nCh, const void *data);
int CameraGetAFLdg(int nCh, void *data);

int CameraISP_ImageGetResolution(u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth);
int CameraISP_ImageStoreEnable(u32 u32Channel, u32 u32Enable, u32 u32PhysicalAddr, u32 u32Width, u32 u32Height, u32 u32Node);
int CameraISP_ImageStoreGetCounter(u32 u32Channel, u32 *pu32IspImageStoreCounter);
int CameraIsp_CaptureHdrPipeRawImage(u32 u32nChannel, u32 u32Enable, u32 u32PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth);
int CameraIsp_CaptureRawImage(u32 u32nChannel, u32 u32Pipe, u32 u32PhysicalAddress);

int CameraIsp_EnableCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn);

int CameraGetAeInitStatus(int nCh, CusAeInitParam_t *pStatus);
int CameraGetAeCurStatus(int nCh, CusAEInfo_t *pStatus);
int CameraSetAeParam(int nCh, CusAEResult_t *pInput);

int CameraGetAwbCurStatus(int nCh, CusAWBInfo_t *pStatus);
int CameraSetAwbParam(int nCh, CusAwbOutput_t *pParam);

int CameraGetAfCurStatus(int nCh, CusAFInfo_t *pStatus);
int CameraSetAfParam(int nCh, CusAfResult_t *pInput);

int CameraIsp_GetFrameMetaDataInfo(u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
int CameraIsp_SensorI2cRead(unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_SensorI2cWrite(unsigned int nCh, CusSensorI2cParam *ptI2cParam);

const char *_GetIspRootPath(void);

s32 MS_CAM_SetRotate(u32 nChannel, MS_CAM_ROTATIONTYPE *RotateType);
s32 MS_CAM_GetRotate(u32 nChannel, MS_CAM_ROTATIONTYPE *RotateType);
s32 MS_CAM_GetSensorID(u32 nChannel, MS_CAM_SENSOR_IDTYPE *SensorID);
s32 MS_CAM_SetMirror(u32 nChannel, MS_CAM_MIRRORTYPE *MirrorType);
s32 MS_CAM_GetMirror(u32 nChannel, MS_CAM_MIRRORTYPE *MirrorType);
s32 MS_CAM_WriteI2C(u32 nChannel, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed, u32 Addr, u32 Data);
s32 MS_CAM_ReadI2C(u32 nChannel, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed, u32 Addr, u32 *data);
s32 MS_CAM_ISP_QuerySensorInfo(u32 nChannel, MS_CAM_SENSORINFO *SensorInfo);
s32 MS_CAM_GetIspRoot(u32 nChannel, char *pIspRoot, u32 u32MaxStrLen);
s32 MS_CAM_ISP_GetAeHwAvgStats(u32 nChannel, ISP_AE_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetAwbHwAvgStats(u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetAwbHwAvgStatsShort(u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetHistoHwStats(u32 nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, u32 nHistoSel);
s32 MS_CAM_ISP_GetRgbIrHistoHwStats(u32 nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats);
s32 MS_CAM_ISP_GetAeInitStatus(u32 nChannel, CusAeInitParam_t *pStatus);
s32 MS_CAM_ISP_GetAeStatus(u32 nChannel, CusAEInfo_t *pStatus);
s32 MS_CAM_ISP_SetAeParam(u32 nChannel, CusAEResult_t *pParam);
s32 MS_CAM_ISP_GetAwbStatus(u32 nChannel, CusAWBInfo_t *pStatus);
s32 MS_CAM_ISP_SetAwbParam(u32 nChannel, CusAWBResult_t *pParam);
s32 MS_CAM_ISP_GetAfStatus(u32 nChannel, CusAFInfo_t *pStatus);
s32 MS_CAM_ISP_SetAfParam(u32 nChannel, CusAfResult_t *pParam);
s32 MS_CAM_ISP_SetCus3AEnable(u32 nChannel, Cus3AEnable_t *pParam);
s32 MS_CAM_ISP_GetFrameMetaInfo(u32 nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus);
s32 MS_CAM_ISP_ReadSensorData(u32 nChannel, CusSensorI2cParam *pParam);
s32 MS_CAM_ISP_WriteSensorData(u32 nChannel, CusSensorI2cParam *pParam);
s32 MS_CAM_ISP_SetAWBWindowBlockRange(u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize);
s32 MS_CAM_ISP_SetAwbWin(u32 nChannel, MS_AWB_WIN awb_win);
s32 MS_CAM_ISP_GetAwbStats(u32 nChannel, MS_AWB_AVGS *stats);
s32 MS_CAM_ISP_AwbStatsEnable(u32 nChannel, MS_BOOL enable);
s32 MS_CAM_ISP_SetWhiteBalance(u32 nChannel, MS_CAM_WHITEBALCONTROLTYPE *WBType);
s32 MS_CAM_ISP_GetWhiteBalance(u32 nChannel, MS_CAM_WHITEBALCONTROLTYPE *WBType);
s32 MS_CAM_ISP_SetAEWindowBlockNumber(u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM eBlkNum);
s32 MS_CAM_ISP_GetAEWindowBlockNumber(u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM *eBlkNum);
s32 MS_CAM_ISP_SetAEWindowBlockRange(u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize);
s32 MS_CAM_ISP_SetAeWin(u32 nChannel, MS_AE_WIN ae_win);
s32 MS_CAM_ISP_GetAeStats(u32 nChannel, MS_AE_AVGS *stats);
s32 MS_CAM_ISP_AeStatsEnable(u32 nChannel, MS_BOOL enable);
s32 MS_CAM_ISP_SetExposure(u32 nChannel, MS_CAM_AE_EXPOSURECONTROLTYPE *ExposureType);
s32 MS_CAM_ISP_GetExposure(u32 nChannel, MS_CAM_AE_EXPOSURECONTROLTYPE *ExposureType);
s32 MS_CAM_ISP_GetAEHWStats(u32 nChannel, void *pBuffer, u32 u4BuffSize);
s32 MS_CAM_ISP_SetHistogramWindow(u32 nChannel, const MS_CAM_AE_HIST_WIN *HistWin);
s32 MS_CAM_ISP_GetHistogramWindow(u32 nChannel, MS_CAM_AE_HIST_WIN *HistWin);
s32 MS_CAM_ISP_SetAWBSampling(u32 nChannel, const MS_AWB_Sample_t *data);
s32 MS_CAM_ISP_GetAWBSampling(u32 nChannel, MS_AWB_Sample_t *data);
s32 MS_CAM_ISP_GetAfHwStats(u32 nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo);
s32 MS_CAM_SetAFWindow(u32 nChannel, MS_CAM_AF_WIN AFWin, u8 Win_id);
s32 MS_CAM_GetAFWindow(u32 nChannel, MS_CAM_AF_WIN *AFWin, u8 Win_id);
s32 MS_CAM_SetAFFilter(u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr);
s32 MS_CAM_GetAFFilter(u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr);
s32 MS_CAM_SetAFFilterSq(u32 nChannel, MS_CAM_AF_SILTER_SQ *data);
s32 MS_CAM_GetAFFilterSq(u32 nChannel, MS_CAM_AF_SILTER_SQ *data);
s32 MS_CAM_SetAFMode(u32 nChannel, MS_CAM_AF_ROI_MODE *data);
s32 MS_CAM_GetAFMode(u32 nChannel, MS_CAM_AF_ROI_MODE *data);
s32 MS_CAM_SetAF_YParam(u32 nChannel, MS_CAM_AF_YPARAM *data);
s32 MS_CAM_GetAF_YParam(u32 nChannel, MS_CAM_AF_YPARAM *data);
s32 MS_CAM_SetAF_Source(u32 nChannel, MS_CAM_AF_SOURCE_e *data);
s32 MS_CAM_GetAF_Source(u32 nChannel, MS_CAM_AF_SOURCE_e *data);
s32 MS_CAM_GetImageResolution(u32 nChannel, MS_CAM_IMAGE_RESOLUTION *data);
s32 MS_CAM_EnableISPOutImage(u32 nChannel, MS_CAM_ISP_OUT_IMAGE *data);
s32 MS_CAM_GetISPOutImageCount(u32 nChannel, MS_U32 *data);
s32 MS_CAM_CaptureHdrRawImage(u32 nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage);
s32 MS_CAM_CaptureRawImage(u32 nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage);
s32 MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter);
s32 MS_CAM_IspApiSet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
s32 MS_CAM_IspApiGet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData);
int DrvAlgoLoadFlashApiBin(unsigned int bIsDayNightMode);
void *DrvAlgoGetIqBinBufPtr(unsigned int nIndex);

#define ISP_SKIP_FUNC_ALGO_API (0x1 << 5)

s32 MS_CAM_SetRotate(u32 nChannel, MS_CAM_ROTATIONTYPE *RotateType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_GetRotate(u32 nChannel, MS_CAM_ROTATIONTYPE *RotateType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_GetSensorID(u32 nChannel, MS_CAM_SENSOR_IDTYPE *SensorID)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_SetMirror(u32 nChannel, MS_CAM_MIRRORTYPE *MirrorType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_GetMirror(u32 nChannel, MS_CAM_MIRRORTYPE *MirrorType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_WriteI2C(u32 nChannel, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed, u32 Addr, u32 Data)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ReadI2C(u32 nChannel, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed, u32 Addr, u32 *data)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_QuerySensorInfo(u32 nChannel, MS_CAM_SENSORINFO *SensorInfo)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_GetIspRoot(u32 nChannel, char *pIspRoot, u32 u32MaxStrLen)
{
    char *pcVar1;
    int iVar2;
    s32 sVar3;

    pcVar1 = _GetIspRootPath();
    iVar2 = CamOsSnprintf(pIspRoot,u32MaxStrLen,"%s",pcVar1);
    if (iVar2 < 0)
    {
        sVar3 = 6;
    }
    else
    {
        sVar3 = 0;
    }
    return sVar3;
}

s32 MS_CAM_ISP_GetAeHwAvgStats(u32 nChannel, ISP_AE_HW_STATISTICS_t *pStats)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetAeStats(nChannel,0,0xb400,pStats->nAvg,&pStats->nBlkX,&pStats->nBlkY);
    if (iVar1 == 0)
    {
        sVar2 = 5;
    }
    else
    {
        sVar2 = 0;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetAwbHwAvgStats(u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetAwbStats(nChannel,0,0x8700,pStats->nAvg,&pStats->nBlkX,&pStats->nBlkY);
    if (iVar1 == 0)
    {
        sVar2 = 5;
    }
    else
    {
        sVar2 = 0;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetAwbHwAvgStatsShort(u32 nChannel, ISP_AWB_HW_STATISTICS_t *pStats)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetAwbStats(nChannel,1,0x8700,pStats->nAvg,&pStats->nBlkX,&pStats->nBlkY);
    if (iVar1 == 0)
    {
        sVar2 = 5;
    }
    else
    {
        sVar2 = 0;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetHistoHwStats(u32 nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, u32 nHistoSel)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetHistoStats(nChannel,nHistoSel,0x100,pStats->nHisto);
    if (iVar1 == 0)
    {
        sVar2 = 5;
    }
    else
    {
        sVar2 = 0;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetRgbIrHistoHwStats(u32 nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetRgbIrHistoStats(nChannel,0x200,pStats->nHisto);
    if (iVar1 == 0)
    {
        sVar2 = 5;
    }
    else
    {
        sVar2 = 0;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetAeInitStatus(u32 nChannel, CusAeInitParam_t *pStatus)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetAeInitStatus(nChannel,(CusAeInitParam_t *)pStatus);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetAeStatus(u32 nChannel, CusAEInfo_t *pStatus)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetAeCurStatus(nChannel,pStatus);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_SetAeParam(u32 nChannel, CusAEResult_t *pParam)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraSetAeParam(nChannel,pParam);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetAwbStatus(u32 nChannel, CusAWBInfo_t *pStatus)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetAwbCurStatus(nChannel,pStatus);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_SetAwbParam(u32 nChannel, CusAWBResult_t *pParam)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraSetAwbParam(nChannel,(CusAwbOutput_t *)pParam);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetAfStatus(u32 nChannel, CusAFInfo_t *pStatus)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraGetAfCurStatus(nChannel,pStatus);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_SetAfParam(u32 nChannel, CusAfResult_t *pParam)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraSetAfParam(nChannel,pParam);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_SetCus3AEnable(u32 nChannel, Cus3AEnable_t *pParam)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraIsp_EnableCus3A(nChannel,pParam);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_GetFrameMetaInfo(u32 nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraIsp_GetFrameMetaDataInfo(nChannel,pStatus);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_ReadSensorData(u32 nChannel, CusSensorI2cParam *pParam)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraIsp_SensorI2cRead(nChannel,pParam);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_WriteSensorData(u32 nChannel, CusSensorI2cParam *pParam)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraIsp_SensorI2cWrite(nChannel,pParam);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_ISP_SetAWBWindowBlockRange(u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize)
{
    s32 ret;
    RECT_t stRect;

    stRect.x = pstAeAwbCropSize->u2CropX;
    stRect.y = pstAeAwbCropSize->u2CropY;
    stRect.w = pstAeAwbCropSize->u2CropW;
    stRect.h = pstAeAwbCropSize->u2CropH;
    ret = CameraSetAwbWinBlockRange(nChannel, &stRect);

    return ret;
}

s32 MS_CAM_ISP_SetAwbWin(u32 nChannel, MS_AWB_WIN awb_win)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_GetAwbStats(u32 nChannel, MS_AWB_AVGS *stats)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_AwbStatsEnable(u32 nChannel, MS_BOOL enable)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_SetWhiteBalance(u32 nChannel, MS_CAM_WHITEBALCONTROLTYPE *WBType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_GetWhiteBalance(u32 nChannel, MS_CAM_WHITEBALCONTROLTYPE *WBType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_SetAEWindowBlockNumber(u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM eBlkNum)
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

    ret = CameraSetAeWinBlock(nChannel, AE_WIN_LIST[eBlkNum][0], AE_WIN_LIST[eBlkNum][1]);

    return ret;
}

s32 MS_CAM_ISP_GetAEWindowBlockNumber(u32 nChannel, MS_CAM_AE_WIN_BLOCK_NUM *eBlkNum)
{
    return 0;
}

s32 MS_CAM_ISP_SetAEWindowBlockRange(u32 nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize)
{
    s32 ret;
    RECT_t stRect;

    stRect.x = pstAeAwbCropSize->u2CropX;
    stRect.y = pstAeAwbCropSize->u2CropY;
    stRect.w = pstAeAwbCropSize->u2CropW;
    stRect.h = pstAeAwbCropSize->u2CropH;
    ret = CameraSetAeWinBlockRange(nChannel, &stRect);

    return ret;
}

s32 MS_CAM_ISP_SetAeWin(u32 nChannel, MS_AE_WIN ae_win)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_GetAeStats(u32 nChannel, MS_AE_AVGS *stats)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_AeStatsEnable(u32 nChannel, MS_BOOL enable)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_SetExposure(u32 nChannel, MS_CAM_AE_EXPOSURECONTROLTYPE *ExposureType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_GetExposure(u32 nChannel, MS_CAM_AE_EXPOSURECONTROLTYPE *ExposureType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_GetAEHWStats(u32 nChannel, void *pBuffer, u32 u4BuffSize)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

s32 MS_CAM_ISP_SetHistogramWindow(u32 nChannel, const MS_CAM_AE_HIST_WIN *HistWin)
{
    CameraSetHistoWins(nChannel,HistWin);
    return 0;
}

s32 MS_CAM_ISP_GetHistogramWindow(u32 nChannel, MS_CAM_AE_HIST_WIN *HistWin)
{
    CameraGetHistoWins(nChannel,HistWin);
    return 0;
}

s32 MS_CAM_ISP_SetAWBSampling(u32 nChannel, const MS_AWB_Sample_t *data)
{
    CameraSetAwbWinBlock(nChannel,data->SizeX,data->SizeY,(u8)data->IncRatio);
    return 0;
}

s32 MS_CAM_ISP_GetAWBSampling(u32 nChannel, MS_AWB_Sample_t *data)
{
    s32 ret = MS_CAM_SUCCESS;
    u32 nBlkNumX, nBlkNumY;
    u8 acc_enh_ratio;

    if (data)
    {
        CameraGetAwbWinBlock(nChannel, &nBlkNumX, &nBlkNumY, &acc_enh_ratio);
        data->SizeX = nBlkNumX;
        data->SizeY = nBlkNumY;
        data->IncRatio = acc_enh_ratio;
    }

    return ret;
}

s32 MS_CAM_ISP_GetAfHwStats(u32 nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo)
{
    u32 row_num;
    u32 uVar1;

    row_num = 0;
    do
    {
        uVar1 = row_num + 1;
        CameraGetAfStats(nChannel,0x1b0,AFInfo->af_stats + row_num,row_num);
        row_num = uVar1;
    } while (uVar1 != 0x10);
    return 0;
}

s32 MS_CAM_SetAFWindow(u32 nChannel, MS_CAM_AF_WIN AFWin, u8 Win_id)
{
    s32 ret = MS_CAM_SUCCESS;

    if (AFWin.end_x > 1023)
    {
        AFWin.end_x = 1023;
        ISPMID_ERR("af win over range, end_x!!\n");
    }

    if (AFWin.end_y > 1023)
    {
        AFWin.end_y = 1023;
        ISPMID_ERR("af win over range, end_y!!\n");
    }

    if (AFWin.end_x <= AFWin.start_x)
    {
        ISPMID_ERR("af win over range, end_x <= start_x!!\n");
        return MS_CAM_ERR_INVALID_PARAM;
    }

    if (AFWin.end_y <= AFWin.start_y)
    {
        ISPMID_ERR("af win over range, end_y <= start_y!!\n");
        return MS_CAM_ERR_INVALID_PARAM;
    }

    CameraSetAFWindow(nChannel, &AFWin, Win_id);

    return ret;
}

s32 MS_CAM_GetAFWindow(u32 nChannel, MS_CAM_AF_WIN *AFWin, u8 Win_id)
{
    CameraGetAFWindow(nChannel,AFWin,Win_id);
    return 0;
}

s32 MS_CAM_SetAFFilter(u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr)
{
    CameraSetAFFilterAttr(nChannel,AFAttr);
    return 0;
}

s32 MS_CAM_GetAFFilter(u32 nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr)
{
    CameraGetAFFilterAttr(nChannel,AFAttr);
    return 0;
}

s32 MS_CAM_SetAFFilterSq(u32 nChannel, MS_CAM_AF_SILTER_SQ *data)
{
    CameraSetAFFilterSq(nChannel,data);
    return 0;
}

s32 MS_CAM_GetAFFilterSq(u32 nChannel, MS_CAM_AF_SILTER_SQ *data)
{
    CameraGetAFFilterSq(nChannel,data);
    return 0;
}

s32 MS_CAM_SetAFMode(u32 nChannel, MS_CAM_AF_ROI_MODE *data)
{
    CameraSetAF_ROI_Mode(nChannel,data);
    return 0;
}

s32 MS_CAM_GetAFMode(u32 nChannel, MS_CAM_AF_ROI_MODE *data)
{
    CameraGetAF_ROI_Mode(nChannel,data);
    return 0;
}

s32 MS_CAM_SetAF_YParam(u32 nChannel, MS_CAM_AF_YPARAM *data)
{
    CameraSetAF_YParam(nChannel,data);
    return 0;
}

s32 MS_CAM_GetAF_YParam(u32 nChannel, MS_CAM_AF_YPARAM *data)
{
    CameraGetAF_YParam(nChannel,data);
    return 0;
}

s32 MS_CAM_SetAF_Source(u32 nChannel, MS_CAM_AF_SOURCE_e *data)
{
    CameraSetAF_Source(nChannel,data);
    return 0;
}

s32 MS_CAM_GetAF_Source(u32 nChannel, MS_CAM_AF_SOURCE_e *data)
{
    CameraGetAF_Source(nChannel,data);
    return 0;
}

s32 MS_CAM_GetImageResolution(u32 nChannel, MS_CAM_IMAGE_RESOLUTION *data)
{
    int iVar1;
    s32 sVar2;

    iVar1 = CameraISP_ImageGetResolution (nChannel,data->u32Node,&data->u32image_width,&data->u32image_height, &data->u32PixelDepth);
    sVar2 = 0;
    if (iVar1 != 0)
    {
        sVar2 = 5;
    }
    return sVar2;
}

s32 MS_CAM_EnableISPOutImage(u32 nChannel, MS_CAM_ISP_OUT_IMAGE *data)
{
    s32 ret;

    if (data->u32physical_address == 0 || data->u32image_width == 0 || data->u32image_height == 0)
        return MS_CAM_ERR_NULL_PTR;

    CameraOS_MutexUnlock();

    CamOsPrintf("[MS_CAM_EnableISPOutImage] node = %d, enable = %d\n", data->u32Node, data->u32enable);

    if (data->u32enable && (data->u32Node == 0 || data->u32Node == 2))
    {
        MS_CAM_CAPTURE_RAW_IMAGE tTempCapRawImage;

        tTempCapRawImage.u32Pipe = 0;
        tTempCapRawImage.u32RawPhysicalAddress = data->u32physical_address;
        ret = MS_CAM_CaptureRawImage(nChannel, &tTempCapRawImage);
    }
    else
        ret = CameraISP_ImageStoreEnable(nChannel, data->u32enable, data->u32physical_address, data->u32image_width, data->u32image_height, data->u32Node);

    CameraOS_MutexLock();

    return ret;
}

s32 MS_CAM_GetISPOutImageCount(u32 nChannel, MS_U32 *data)
{
    s32 ret;

    ret = CameraISP_ImageStoreGetCounter(nChannel, data);

    return ret;
}

s32 MS_CAM_CaptureHdrRawImage(u32 nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage)
{
    s32 ret;

    if (tHdrRawImage->u32HdrRawPhysicalAddress == 0 || tHdrRawImage->u32HdrRawImageWidth == 0 || tHdrRawImage->u32HdrRawImageHeight == 0)
        return MS_CAM_ERR_NULL_PTR;

    CamOsPrintf("[%s] node = %d, enable = %d\n", __FUNCTION__, tHdrRawImage->u32HdrRawNode, tHdrRawImage->u32HdrRawEnable);
    if (tHdrRawImage->u32HdrRawEnable)
    {
        MS_CAM_CAPTURE_RAW_IMAGE tTempCapRawImage;

        tTempCapRawImage.u32Pipe = 1;
        tTempCapRawImage.u32RawPhysicalAddress = tHdrRawImage->u32HdrRawPhysicalAddress;
        CamOsPrintf("[%s] MIU = 0x%x\n", __FUNCTION__, tTempCapRawImage.u32RawPhysicalAddress);
        ret = MS_CAM_CaptureRawImage(nChannel, &tTempCapRawImage);
    }
    else
        ret = CameraIsp_CaptureHdrPipeRawImage(nChannel, 0, tHdrRawImage->u32HdrRawPhysicalAddress, tHdrRawImage->u32HdrRawImageWidth, tHdrRawImage->u32HdrRawImageHeight, tHdrRawImage->u32HdrRawPixelDepth);

    return ret;
}

s32 MS_CAM_CaptureRawImage(u32 nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage)
{
    int iVar1;

    if ((ptCapRawImage != NULL) && (ptCapRawImage->u32RawPhysicalAddress != 0))
    {
        iVar1 = CameraIsp_CaptureRawImage (nChannel,ptCapRawImage->u32Pipe,ptCapRawImage->u32RawPhysicalAddress);
        return iVar1;
    }
    return 0xc;
}

extern IspMidHandle_t g_tIspMidHandler;
extern unsigned int g_nIspSkipFuncFlag;

u8 IspMid_GetSync3AChannel(u32 nMasterSyncCh, IspMidChData_t *pMasterSyncChData, u32 *pTotalSlaveChNum, u32 *pSlaveSyncCh);

static IspCmdFilter_t gCmdFilter;

s32 MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter)
{
    gCmdFilter = *pCmdFilter;
    return MS_CAM_SUCCESS;
}

#define ISPMID_API_SIZE_ERR(name, correct, input) \
    ISPMID_ERR("[ERROR - ISP API " name "] Structure size not match (correct,input) = (%5d,%5d)\n", correct, input)

s32 MS_CAM_IspApiSet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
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
        CameraOS_MutexLock();
        if (nSize != sizeof(Cus3AEnable_t))
        {
            ISPMID_API_SIZE_ERR("GET CUS_3A_ENABLE", sizeof(Cus3AEnable_t), nSize);
            ret = MS_CAM_ERR_SIZE_MISMATCH;
        }
        else
            ret = MS_CAM_ISP_SetCus3AEnable(nChannel, &pApiData->stCus3AEnable);
        CameraOS_MutexUnlock();
        return ret;
    }
    CameraOS_MutexLock();
    if (g_tIspMidHandler.pChData[nChannel] == NULL)
    {
        ISPMID_ERR("[%s][ERROR - ISP channel [%d] have NOT been created.\n", __FUNCTION__, nChannel);
        CameraOS_MutexUnlock();
        return MS_CAM_ERR_FAIL;
    }
    hAe = g_tIspMidHandler.pChData[nChannel]->tAe.hAe;
    hAwb = g_tIspMidHandler.pChData[nChannel]->tAwb.hAwb;
    hIq = g_tIspMidHandler.pChData[nChannel]->tIq[g_tIspMidHandler.pChData[nChannel]->ntIq_active_index].hIq;
    if (nCtlID >= ID_API_ISP_AE_BASE && nCtlID <= ID_API_ISP_AE_END && hAe == NULL)
    {
        CameraOS_MutexUnlock();
        return MS_CAM_ERR_FAIL;
    }
    if (nCtlID < ID_API_ISP_AWB_BASE || nCtlID > ID_API_ISP_AWB_END || hAwb != NULL)
    {
        if (hIq == NULL)
        {
            CameraOS_MutexUnlock();
            return MS_CAM_ERR_FAIL;
        }
        if ((nCtlID >= ID_API_ISP_IQ_BASE && nCtlID <= ID_API_ISP_AF_END) || (nCtlID >= ID_API_CALIBRATION_20_BASE && nCtlID <= ID_API_PLUGIN_END))
        {
            if (!(g_nIspSkipFuncFlag & ISP_SKIP_FUNC_ALGO_API))
                DrvAlgo_IF_ApiSet(nCtlID, hAe, hAwb, hAf, hIq, nSize, pData);
            {
                u32 nSlaveCh[4];
                u32 nSlaveCnt = 0;
                u32 i;
                if (IspMid_GetSync3AChannel(nChannel, g_tIspMidHandler.pChData[nChannel], &nSlaveCnt, nSlaveCh))
                {
                    for (i = 0; i < nSlaveCnt; i++)
                    {
                        IspMidChData_t *pSyncData = g_tIspMidHandler.pChData[nSlaveCh[i]];
                        DrvAlgo_IF_ApiSet(nCtlID, pSyncData->tAe.hAe, pSyncData->tAwb.hAwb, NULL, pSyncData->tIq[pSyncData->ntIq_active_index].hIq, nSize, pData);
                    }
                }
            }
            ret = MS_CAM_SUCCESS;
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
                        ret = MS_CAM_ISP_SetAeParam(nChannel, &pApiData->stCusAEResult);
                    break;
                case ID_API_CUS_AWB_SET_PARAM:
                    if (nSize != sizeof(CusAWBResult_t))
                    {
                        ISPMID_API_SIZE_ERR("GET CUS_AWB_SET_PARAM", sizeof(CusAWBResult_t), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_ISP_SetAwbParam(nChannel, &pApiData->stCusAWBResult);
                    break;
                case ID_API_ISP_DeBugLevel_AE:
                    {
                        AeInfo_t *pAe = &g_tIspMidHandler.pChData[nChannel]->tAe;
                        if (pAe != NULL)
                        {
                            pAe->tAeDbg.AE_DEBUG_LEVEL = pApiData->s32AEDebugLev;
                            ret = MS_CAM_SUCCESS;
                        }
                        else
                        {
                            ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                            ret = MS_CAM_ERR_FAIL;
                        }
                    }
                    break;
                case ID_API_ISP_DeBugLevel_AWB:
                    {
                        AwbInfo_t *pAwb = &g_tIspMidHandler.pChData[nChannel]->tAwb;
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
                    g_tIspMidHandler.pChData[nChannel]->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames = pApiData->s32AwbPerFrames;
                    if (g_tIspMidHandler.pChData[nChannel]->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames > 100)
                        g_tIspMidHandler.pChData[nChannel]->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames = 100;
                    ret = MS_CAM_SUCCESS;
                    break;
                case ID_API_CUS_AE_CROP_SIZE:
                    if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                    {
                        ISPMID_API_SIZE_ERR("SET AE_CROP_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_ISP_SetAEWindowBlockRange(nChannel, &pApiData->stAeCropSize);
                    break;
                case ID_API_CUS_AWB_CROP_SIZE:
                    if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                    {
                        ISPMID_API_SIZE_ERR("SET AWB_CROP_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_ISP_SetAWBWindowBlockRange(nChannel, &pApiData->stAwbCropSize);
                    break;
                case ID_API_CUS_AE_WINDOW_BLOCK_NUMBER:
                    if (nSize != sizeof(MS_CAM_AE_WIN_BLOCK_NUM))
                    {
                        ISPMID_API_SIZE_ERR("SET AE_WINDOW_BLOCK_NUMBER", sizeof(MS_CAM_AE_WIN_BLOCK_NUM), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_ISP_SetAEWindowBlockNumber(nChannel, pApiData->stAeWinBlockNum);
                    break;
                case ID_API_CUS_AE_HISTOGRAM_WINDOW:
                    if (nSize != sizeof(MS_CAM_AE_HIST_WIN))
                    {
                        ISPMID_API_SIZE_ERR("SET AE_HISTOGRAM_WINDOW", sizeof(MS_CAM_AE_HIST_WIN), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_ISP_SetHistogramWindow(nChannel, &pApiData->stAeHistWin);
                    break;
                case ID_API_CUS_AWB_SAMPLING:
                    if (nSize != sizeof(MS_AWB_Sample_t))
                    {
                        ISPMID_API_SIZE_ERR("SET AWB_SAMPLING", sizeof(MS_AWB_Sample_t), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_ISP_SetAWBSampling(nChannel, &pApiData->stAwbSample);
                    break;
                case ID_API_CUS_AF_FILTER:
                    if (nSize != sizeof(MS_CAM_AF_FILTER_ATTR))
                    {
                        ISPMID_API_SIZE_ERR("SET AF_FILTER", sizeof(MS_CAM_AF_FILTER_ATTR), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_SetAFFilter(nChannel, &pApiData->tAfFilter);
                    break;
                case ID_API_CUS_AF_WINDOW:
                    if (nSize != sizeof(MS_CAM_AF_WINDOW_TYPE_t))
                    {
                        ISPMID_API_SIZE_ERR("SET AF_WINDOW", sizeof(MS_CAM_AF_FILTER_ATTR), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_SetAFWindow(nChannel, pApiData->tAFWindow.stParaAPI, pApiData->tAFWindow.u8WindowIndex);
                    break;
                case ID_API_CUS_AF_FILTER_SQUARE:
                    if (nSize != 52)
                    {
                        ISPMID_API_SIZE_ERR("SET AF_FILTER_SQ", 52, nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = CameraSetAFFilterSq(nChannel, pData);
                    break;
                case ID_API_CUS_AF_MODE:
                    if (nSize != sizeof(MS_CAM_AF_ROI_MODE))
                    {
                        ISPMID_API_SIZE_ERR("SET AF_MDOE", sizeof(MS_CAM_AF_ROI_MODE), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_SetAFMode(nChannel, &pApiData->tAfRoiMode);
                    break;
                case ID_API_CUS_AF_YPARAM:
                    if (nSize != sizeof(MS_CAM_AF_YPARAM))
                    {
                        ISPMID_API_SIZE_ERR("SET AF_YPARAM", sizeof(MS_CAM_AF_YPARAM), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_SetAF_YParam(nChannel, &pApiData->tAfYParam);
                    break;
                case ID_API_ISP_DeBugLevel_AF:
                    {
                        AfInfo_t *pAf = &g_tIspMidHandler.pChData[nChannel]->tAf;
                        if (pAf == NULL)
                        {
                            ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                            pAf->tAfDbg.AF_DEBUG_LEVEL = 0;
                        }
                        pAf->tAfDbg.AF_DEBUG_LEVEL = pApiData->s32AFDebugLev;
                        ret = MS_CAM_SUCCESS;
                    }
                    break;
                case ID_API_CUS_AF_SOURCE:
                    if (nSize != sizeof(MS_CAM_AF_SOURCE_e))
                    {
                        ISPMID_API_SIZE_ERR("SET AF_SOURCE", sizeof(MS_CAM_AF_SOURCE_e), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_SetAF_Source(nChannel, &pApiData->tAfSource);
                    break;
                case ID_API_CUS_CAPTURE_HDR_RAW_IMAGE:
                    if (nSize != sizeof(MS_CAM_HDR_RAW_IMAGE))
                    {
                        ISPMID_API_SIZE_ERR("SET HDR RAW IMAGE", sizeof(MS_CAM_HDR_RAW_IMAGE), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_CaptureHdrRawImage(nChannel, &pApiData->tHdrRawImage);
                    break;
                case ID_API_CUS_I2C_ACCESS:
                    if (nSize != sizeof(CusSensorI2cParam))
                    {
                        ISPMID_API_SIZE_ERR("ID_API_CUS_I2C_ACCESS", sizeof(CusSensorI2cParam), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_ISP_WriteSensorData(nChannel, &pApiData->stSensorI2cParam);
                    break;
                case ID_API_CUS_AF_SET_PARAM:
                    if (nSize != sizeof(CusAfResult_t))
                    {
                        ISPMID_API_SIZE_ERR("ID_API_CUS_AF_SET_PARAM", sizeof(CusAfResult_t), nSize);
                        ret = MS_CAM_ERR_SIZE_MISMATCH;
                    }
                    else
                        ret = MS_CAM_ISP_SetAfParam(nChannel, &pApiData->stCusAfResult);
                    break;
                default:
                    ret = MS_CAM_ERR_UNKNOWN_ID;
                    ISPMID_ERR("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n", nCtlID);
                    break;
            }
        }
        CameraOS_MutexUnlock();
        return ret;
    }
    CameraOS_MutexUnlock();
    return MS_CAM_ERR_FAIL;
}

s32 MS_CAM_IspApiGet(u32 nChannel, u32 nCtlID, u32 nSize, void *pData)
{
    s32 ret = MS_CAM_SUCCESS;
    IspuData_u *pApiData = (IspuData_u *)pData;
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
        CameraOS_MutexLock();
        if (nSize != sizeof(MS_CAM_ISP_ROOT_PATH_T))
        {
            ISPMID_API_SIZE_ERR("ID_API_COMMON_ISPROOT", sizeof(MS_CAM_ISP_ROOT_PATH_T), nSize);
            ret = MS_CAM_ERR_SIZE_MISMATCH;
        }
        else
            ret = MS_CAM_GetIspRoot(nChannel, (char *)pApiData->stIspRoot.strIspRoot, nSize);
        CameraOS_MutexUnlock();
        return ret;
    }
    CameraOS_MutexLock();
    if (g_tIspMidHandler.pChData[nChannel] == NULL)
    {
        if (nCtlID != ID_API_ISP_IQ_PARAM_INIT_STATUS)
            ISPMID_ERR("[%s][ERROR - ISP channel [%d] have NOT been created.\n", __FUNCTION__, nChannel);
        CameraOS_MutexUnlock();
        return MS_CAM_ERR_FAIL;
    }
    hAwb = g_tIspMidHandler.pChData[nChannel]->tAwb.hAwb;
    hIq = g_tIspMidHandler.pChData[nChannel]->tIq[g_tIspMidHandler.pChData[nChannel]->ntIq_active_index].hIq;
    if (nCtlID >= ID_API_ISP_AE_BASE && nCtlID <= ID_API_ISP_AE_END && g_tIspMidHandler.pChData[nChannel]->tAe.hAe == NULL)
    {
        CameraOS_MutexUnlock();
        return MS_CAM_ERR_FAIL;
    }
    if (nCtlID >= ID_API_ISP_AWB_BASE && nCtlID <= ID_API_ISP_AWB_END && hAwb == NULL)
    {
        CameraOS_MutexUnlock();
        return MS_CAM_ERR_FAIL;
    }
    if (hIq == NULL)
    {
        CameraOS_MutexUnlock();
        return MS_CAM_ERR_FAIL;
    }
    if ((nCtlID < ID_API_ISP_IQ_BASE || nCtlID > ID_API_ISP_AF_END) && (nCtlID < ID_API_CALIBRATION_20_BASE || nCtlID > ID_API_PLUGIN_END))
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
                    ret = MS_CAM_ISP_GetAeHwAvgStats(nChannel, &pApiData->stAeHwAvgStats);
                break;
            case ID_API_CUS_AE_HW_HISTO_0_STATS:
                if (nSize != sizeof(ISP_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_HISTO_0_STATS", sizeof(ISP_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetHistoHwStats(nChannel, &pApiData->stHistoHwStats, 0);
                break;
            case ID_API_CUS_AE_HW_HISTO_1_STATS:
                if (nSize != sizeof(ISP_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_HISTO_1_STATS", sizeof(ISP_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetHistoHwStats(nChannel, &pApiData->stHistoHwStats, 1);
                break;
            case ID_API_CUS_AE_HW_RGBIR_HISTO_STATS:
                if (nSize != sizeof(ISP_RGBIR_HISTO_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AE_HW_RGBIR_HISTO_STATS", sizeof(ISP_RGBIR_HISTO_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetRgbIrHistoHwStats(nChannel, &pApiData->stRgbIrHistoHwStats);
                break;
            case ID_API_ISP_DeBugLevel_AE:
                {
                    AeInfo_t *pAe = &g_tIspMidHandler.pChData[nChannel]->tAe;
                    if (pAe == NULL)
                    {
                        ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                        ret = MS_CAM_ERR_FAIL;
                    }
                    else
                        pApiData->s32AEDebugLev = pAe->tAeDbg.AE_DEBUG_LEVEL;
                }
                break;
            case ID_API_CUS_AE_GET_INIT_STATUS:
                if (nSize != sizeof(CusAEInitParam_t))
                {
                    ISPMID_API_SIZE_ERR("GET ID_API_CUS_AE_GET_INIT_STATUS", sizeof(CusAEInitParam_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAeInitStatus(nChannel, pData);
                break;
            case ID_API_CUS_AE_GET_CUR_STATUS:
                if (nSize != sizeof(CusAEInfo_t))
                {
                    ISPMID_API_SIZE_ERR("GET CUS_AE_GET_CUR_STATUS", sizeof(CusAEInfo_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAeStatus(nChannel, &pApiData->stCusAEInfo);
                break;
            case ID_API_CUS_AWB_GET_CUR_STATUS:
                if (nSize != sizeof(CusAWBInfo_t))
                {
                    ISPMID_API_SIZE_ERR("GET CUS_AWB_GET_CUR_STATUS", sizeof(CusAWBInfo_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAwbStatus(nChannel, &pApiData->stCusAWBInfo);
                break;
            case ID_API_CUS_AWB_HW_AVG_STATS:
                if (nSize != sizeof(ISP_AWB_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AWB_HW_AVG_STATS", sizeof(ISP_AWB_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAwbHwAvgStats(nChannel, &pApiData->stAwbHWStats);
                break;
            case ID_API_CUS_AWB_HW_AVG_STATS_SHORT:
                if (nSize != sizeof(ISP_AWB_HW_STATISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AWB_HW_AVG_STATS", sizeof(ISP_AWB_HW_STATISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAwbHwAvgStatsShort(nChannel, &pApiData->stAwbHWStats);
                break;
            case ID_API_ISP_DeBugLevel_AWB:
                {
                    AwbInfo_t *pAwb = &g_tIspMidHandler.pChData[nChannel]->tAwb;
                    if (pAwb == NULL)
                    {
                        ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                        ret = MS_CAM_ERR_FAIL;
                    }
                    else
                        pApiData->s32AWBDebugLev = pAwb->tAwbDbg.AWB_DEBUG_LEVEL;
                }
                break;
            case ID_API_ISP_DeBugLevel_AWB_PERIOD:
                pApiData->s32AwbPerFrames = g_tIspMidHandler.pChData[nChannel]->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames;
                break;
            case ID_API_CUS_AE_WINDOW_BLOCK_NUMBER:
                if (nSize != sizeof(MS_CAM_AE_WIN_BLOCK_NUM))
                {
                    ISPMID_API_SIZE_ERR("SET AE_WINDOW_BLOCK_NUMBER", sizeof(MS_CAM_AE_WIN_BLOCK_NUM), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAEWindowBlockNumber(nChannel, &pApiData->stAeWinBlockNum);
                break;
            case ID_API_CUS_AE_CROP_SIZE:
                if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                {
                    ISPMID_API_SIZE_ERR("GET AE_CROP_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                break;
            case ID_API_CUS_AWB_CROP_SIZE:
                if (nSize != sizeof(MS_CAM_AE_AWB_CROP_SIZE))
                {
                    ISPMID_API_SIZE_ERR("GET AWB_CROP_SIZE", sizeof(MS_CAM_AE_AWB_CROP_SIZE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                break;
            case ID_API_CUS_AE_HISTOGRAM_WINDOW:
                if (nSize != sizeof(MS_CAM_AE_HIST_WIN))
                {
                    ISPMID_API_SIZE_ERR("SET AE_HISTOGRAM_WINDOW", sizeof(MS_CAM_AE_HIST_WIN), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetHistogramWindow(nChannel, &pApiData->stAeHistWin);
                break;
            case ID_API_CUS_AWB_SAMPLING:
                if (nSize != sizeof(MS_AWB_Sample_t))
                {
                    ISPMID_API_SIZE_ERR("SET AWB_SAMPLING", sizeof(MS_AWB_Sample_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAWBSampling(nChannel, &pApiData->stAwbSample);
                break;
            case ID_API_CUS_AF_STATS:
                if (nSize != sizeof(ISP_AF_HW_STATSISTICS_t))
                {
                    ISPMID_API_SIZE_ERR("GET AF_QUERY_FOCUS_INFO", sizeof(ISP_AF_HW_STATSISTICS_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAfHwStats(nChannel, pData);
                break;
            case ID_API_CUS_AF_WINDOW:
                if (nSize != sizeof(MS_CAM_AF_WINDOW_TYPE_t))
                {
                    ISPMID_API_SIZE_ERR("GET AF_WINDOW", sizeof(MS_CAM_AF_WIN), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAFWindow(nChannel, &pApiData->tAFWindow.stParaAPI, pApiData->tAFWindow.u8WindowIndex);
                break;
            case ID_API_CUS_AF_FILTER:
                if (nSize != sizeof(MS_CAM_AF_FILTER_ATTR))
                {
                    ISPMID_API_SIZE_ERR("GET AF_FILTER", sizeof(MS_CAM_AF_FILTER_ATTR), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAFFilter(nChannel, &pApiData->tAfFilter);
                break;
            case ID_API_CUS_AF_FILTER_SQUARE:
                if (nSize != 52)
                {
                    ISPMID_API_SIZE_ERR("SET AF_FILTER_SQ", 52, nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = CameraGetAFFilterSq(nChannel, pData);
                break;
            case ID_API_CUS_AF_MODE:
                if (nSize != sizeof(MS_CAM_AF_ROI_MODE))
                {
                    ISPMID_API_SIZE_ERR("SET AF_MDOE", sizeof(MS_CAM_AF_ROI_MODE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAFMode(nChannel, &pApiData->tAfRoiMode);
                break;
            case ID_API_CUS_AF_YPARAM:
                if (nSize != sizeof(MS_CAM_AF_YPARAM))
                {
                    ISPMID_API_SIZE_ERR("SET AF_MDOE", sizeof(MS_CAM_AF_YPARAM), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAF_YParam(nChannel, &pApiData->tAfYParam);
                break;
            case ID_API_CUS_AF_SOURCE:
                if (nSize != sizeof(MS_CAM_AF_SOURCE_e))
                {
                    ISPMID_API_SIZE_ERR("SET AF_SOURCE", sizeof(MS_CAM_AF_SOURCE_e), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetAF_Source(nChannel, &pApiData->tAfSource);
                break;
            case ID_API_ISP_DeBugLevel_AF:
                {
                    AfInfo_t *pAf = &g_tIspMidHandler.pChData[nChannel]->tAf;
                    if (pAf == NULL)
                    {
                        ISPMID_ERR("[%s] - [Warning] AeInfo_t is equal empty pointer.\n", __FUNCTION__);
                        pApiData->s32AFDebugLev = 0;
                    }
                    pApiData->s32AFDebugLev = pAf->tAfDbg.AF_DEBUG_LEVEL;
                }
                break;
            case ID_API_CUS_GET_IMAGE_RESOLUTION:
                if (nSize != sizeof(MS_CAM_IMAGE_RESOLUTION))
                {
                    ISPMID_API_SIZE_ERR("SET AF_MDOE", sizeof(MS_CAM_IMAGE_RESOLUTION), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetImageResolution(nChannel, &pApiData->tImageResolution);
                break;
            case ID_API_CUS_ENABLE_ISP_OUT_IMAGE:
                if (nSize != sizeof(MS_CAM_ISP_OUT_IMAGE))
                {
                    ISPMID_API_SIZE_ERR("GET ISP_OUT", sizeof(MS_CAM_ISP_OUT_IMAGE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_EnableISPOutImage(nChannel, &pApiData->tISPOutImage);
                break;
            case ID_API_CUS_GET_ISP_OUT_IMAGE_COUNT:
                if (nSize != sizeof(MS_U32))
                {
                    ISPMID_API_SIZE_ERR("SET AF_MDOE", sizeof(MS_U32), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_GetISPOutImageCount(nChannel, &pApiData->uISPOutImageCount);
                break;
            case ID_API_CUS_CAPTURE_RAW_IMAGE:
                if (nSize != sizeof(MS_CAM_CAPTURE_RAW_IMAGE))
                {
                    ISPMID_API_SIZE_ERR("GET CAPTURE_RAW_IMAGE", sizeof(MS_CAM_CAPTURE_RAW_IMAGE), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_CaptureRawImage(nChannel, &pApiData->tCaptureRawImage);
                break;
            case ID_API_CUS_FRAME_META_INFO:
                if (nSize != sizeof(MS_CAM_ISP_FRAME_META_INFO_T))
                {
                    ISPMID_API_SIZE_ERR("ID_API_CUS_FRAME_META_INFO", sizeof(MS_CAM_ISP_FRAME_META_INFO_T), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetFrameMetaInfo(nChannel, &pApiData->stFrameMetaInfo);
                break;
            case ID_API_CUS_I2C_ACCESS:
                if (nSize != sizeof(CusSensorI2cParam))
                {
                    ISPMID_API_SIZE_ERR("ID_API_CUS_I2C_ACCESS", sizeof(CusSensorI2cParam), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_ReadSensorData(nChannel, &pApiData->stSensorI2cParam);
                break;
            case ID_API_CUS_AF_GET_CUR_STATUS:
                if (nSize != sizeof(CusAFInfo_t))
                {
                    ISPMID_API_SIZE_ERR("ID_API_CUS_AF_GET_CUR_STATIS", sizeof(CusAFInfo_t), nSize);
                    ret = MS_CAM_ERR_SIZE_MISMATCH;
                }
                else
                    ret = MS_CAM_ISP_GetAfStatus(nChannel, &pApiData->stCusAFInfo);
                break;
            default:
                ret = MS_CAM_ERR_UNKNOWN_ID;
                ISPMID_ERR("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n", nCtlID);
                break;
        }
    }
    else
        DrvAlgo_IF_ApiGet(nCtlID, g_tIspMidHandler.pChData[nChannel]->tAe.hAe, hAwb, hAf, hIq, nSize, pData);
    CameraOS_MutexUnlock();
    return ret;
}


int DrvAlgoLoadFlashApiBin(unsigned int bIsDayNightMode)
{
    return 0;
}

void *DrvAlgoGetIqBinBufPtr(unsigned int nIndex)
{
    return NULL;
}
