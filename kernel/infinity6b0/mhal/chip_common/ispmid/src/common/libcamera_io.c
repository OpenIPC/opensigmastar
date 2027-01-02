#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../pub/libcamera_error_code.h"
#include "../../../ispalgo/hal/infinity6b0/pub/mi_isp_iq_datatype.h"
#include "../../pub/libcamera_io.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_af1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_alsc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bnr.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ci.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_decomp.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_dpc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gain1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_hdr.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_log.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_lsc.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_shp.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_sta.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee0.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee1.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yee2.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp_yuv.h"
#include "../../../isp/hal/infinity6b0/pub/iNfinity6b0_reg_isp0.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/hal/infinity6b0/pub/hal_isp.h"
#include "../../../isp/hal/infinity6b0/pub/hal_isp_shadow.h"
#include "../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../../ispalgo/hal/infinity6b0/inc/common/dbg_id.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../inc/isp_utility.h"
#include "../../inc/libcamera_private.h"
#include "../../../ispalgo/hal/infinity6b0/inc/camalgo/iq_regset.h"
#include "../../../ispalgo/drv/inc/camalgo/drv_cam_autowhitebalance.h"
#include "../../../ispalgo/drv/inc/camalgo/drv_cam_autoexposure.h"
#include "../../../ispalgo/hal/infinity6b0/inc/camalgo/iq_struct.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"

int CameraSetEarlyAeDone(int nCh, MS_CAM_EARLY_AE_DONE_T *ptIspEarlyAeDone);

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

int CameraIsp_GetFrameMetaDataInfo(u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
int CameraIsp_SensorI2cRead(unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_SensorI2cWrite(unsigned int nCh, CusSensorI2cParam *ptI2cParam);

const char *_GetIspRootPath(void);

int MS_CAM_SetRotate(unsigned int nChannel, MS_CAM_ROTATIONTYPE *RotateType);
int MS_CAM_GetRotate(unsigned int nChannel, MS_CAM_ROTATIONTYPE *RotateType);
int MS_CAM_GetSensorID(unsigned int nChannel, MS_CAM_SENSOR_IDTYPE *SensorID);
int MS_CAM_SetMirror(unsigned int nChannel, MS_CAM_MIRRORTYPE *MirrorType);
int MS_CAM_GetMirror(unsigned int nChannel, MS_CAM_MIRRORTYPE *MirrorType);
int MS_CAM_WriteI2C(unsigned int nChannel, unsigned int SlaveAddr, unsigned int AddrWidth, unsigned int DataWidth, unsigned int I2CSpeed, unsigned int Addr, unsigned int Data);
int MS_CAM_ReadI2C(unsigned int nChannel, unsigned int SlaveAddr, unsigned int AddrWidth, unsigned int DataWidth, unsigned int I2CSpeed, unsigned int Addr, unsigned int *data);
int MS_CAM_ISP_QuerySensorInfo(unsigned int nChannel, MS_CAM_SENSORINFO *SensorInfo);
int MS_CAM_GetIspRoot(unsigned int nChannel, char *pIspRoot, unsigned int u32MaxStrLen);
int MS_CAM_ISP_GetAeHwAvgStats(unsigned int nChannel, ISP_AE_HW_STATISTICS_t *pStats);
int MS_CAM_ISP_GetAwbHwAvgStats(unsigned int nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
int MS_CAM_ISP_GetAwbHwAvgStatsShort(unsigned int nChannel, ISP_AWB_HW_STATISTICS_t *pStats);
int MS_CAM_ISP_GetHistoHwStats(unsigned int nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, unsigned int nHistoSel);
int MS_CAM_ISP_GetRgbIrHistoHwStats(unsigned int nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats);
int MS_CAM_ISP_GetAeInitStatus(unsigned int nChannel, CusAeInitParam_t *pStatus);
int MS_CAM_ISP_GetAeStatus(unsigned int nChannel, CusAEInfo_t *pStatus);
int MS_CAM_ISP_SetAeParam(unsigned int nChannel, CusAEResult_t *pParam);
int MS_CAM_ISP_GetAwbStatus(unsigned int nChannel, CusAWBInfo_t *pStatus);
int MS_CAM_ISP_SetAwbParam(unsigned int nChannel, CusAWBResult_t *pParam);
int MS_CAM_ISP_SetCus3AEnable(unsigned int nChannel, Cus3AEnable_t *pParam);
int MS_CAM_ISP_GetFrameMetaInfo(unsigned int nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus);
int MS_CAM_ISP_ReadSensorData(unsigned int nChannel, CusSensorI2cParam *pParam);
int MS_CAM_ISP_WriteSensorData(unsigned int nChannel, CusSensorI2cParam *pParam);
int MS_CAM_ISP_SetEarlyAeDone(unsigned int nChannel, MS_CAM_EARLY_AE_DONE_T *ptCamEarlyAeDone);
int MS_CAM_ISP_SetAWBWindowBlockRange(unsigned int nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize);
int MS_CAM_ISP_SetAwbWin(unsigned int nChannel, MS_AWB_WIN awb_win);
int MS_CAM_ISP_GetAwbStats(unsigned int nChannel, MS_AWB_AVGS *stats);
int MS_CAM_ISP_AwbStatsEnable(unsigned int nChannel, unsigned char enable);
int MS_CAM_ISP_SetWhiteBalance(unsigned int nChannel, MS_CAM_WHITEBALCONTROLTYPE *WBType);
int MS_CAM_ISP_GetWhiteBalance(unsigned int nChannel, MS_CAM_WHITEBALCONTROLTYPE *WBType);
int MS_CAM_ISP_SetAEWindowBlockNumber(unsigned int nChannel, MS_CAM_AE_WIN_BLOCK_NUM eBlkNum);
inline int MS_CAM_ISP_GetAEWindowBlockNumber(unsigned int nChannel, MS_CAM_AE_WIN_BLOCK_NUM *eBlkNum);
int MS_CAM_ISP_SetAEWindowBlockRange(unsigned int nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize);
int MS_CAM_ISP_SetAeWin(unsigned int nChannel, MS_AE_WIN ae_win);
int MS_CAM_ISP_GetAeStats(unsigned int nChannel, MS_AE_AVGS *stats);
int MS_CAM_ISP_AeStatsEnable(unsigned int nChannel, unsigned char enable);
int MS_CAM_ISP_SetExposure(unsigned int nChannel, MS_CAM_AE_EXPOSURECONTROLTYPE *ExposureType);
int MS_CAM_ISP_GetExposure(unsigned int nChannel, MS_CAM_AE_EXPOSURECONTROLTYPE *ExposureType);
int MS_CAM_ISP_GetAEHWStats(unsigned int nChannel, void *pBuffer, unsigned int u4BuffSize);
inline int MS_CAM_ISP_SetHistogramWindow(unsigned int nChannel, const MS_CAM_AE_HIST_WIN *HistWin);
inline int MS_CAM_ISP_GetHistogramWindow(unsigned int nChannel, MS_CAM_AE_HIST_WIN *HistWin);
int MS_CAM_ISP_SetAWBSampling(unsigned int nChannel, const MS_AWB_Sample_t *data);
int MS_CAM_ISP_GetAWBSampling(unsigned int nChannel, MS_AWB_Sample_t *data);
int MS_CAM_ISP_GetAfHwStats(unsigned int nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo);
int MS_CAM_SetAFWindow(unsigned int nChannel, MS_CAM_AF_WIN AFWin, unsigned char Win_id);
inline int MS_CAM_GetAFWindow(unsigned int nChannel, MS_CAM_AF_WIN *AFWin, unsigned char Win_id);
inline int MS_CAM_SetAFFilter(unsigned int nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr);
inline int MS_CAM_GetAFFilter(unsigned int nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr);
inline int MS_CAM_SetAFFilterSq(unsigned int nChannel, MS_CAM_AF_SILTER_SQ *data);
inline int MS_CAM_GetAFFilterSq(unsigned int nChannel, MS_CAM_AF_SILTER_SQ *data);
inline int MS_CAM_SetAFMode(unsigned int nChannel, MS_CAM_AF_ROI_MODE *data);
inline int MS_CAM_GetAFMode(unsigned int nChannel, MS_CAM_AF_ROI_MODE *data);
int MS_CAM_GetImageResolution(unsigned int nChannel, MS_CAM_IMAGE_RESOLUTION *data);
int MS_CAM_EnableISPOutImage(unsigned int nChannel, MS_CAM_ISP_OUT_IMAGE *data);
inline int MS_CAM_GetISPOutImageCount(unsigned int nChannel, unsigned int *data);
int MS_CAM_CaptureHdrRawImage(unsigned int nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage);
int MS_CAM_CaptureRawImage(unsigned int nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage);
int MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter);
int MS_CAM_IspApiSet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData);
int MS_CAM_IspApiGet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData);
int DrvAlgoLoadFlashApiBin(unsigned int bIsDayNightMode);
void *DrvAlgoGetIqBinBufPtr(unsigned int nIndex);

#define ISP_SKIP_FUNC_ALGO_API (0x1 << 5)

int MS_CAM_SetRotate(unsigned int nChannel, MS_CAM_ROTATIONTYPE *RotateType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_GetRotate(unsigned int nChannel, MS_CAM_ROTATIONTYPE *RotateType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_GetSensorID(unsigned int nChannel, MS_CAM_SENSOR_IDTYPE *SensorID)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_SetMirror(unsigned int nChannel, MS_CAM_MIRRORTYPE *MirrorType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_GetMirror(unsigned int nChannel, MS_CAM_MIRRORTYPE *MirrorType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_WriteI2C(unsigned int nChannel, unsigned int SlaveAddr, unsigned int AddrWidth, unsigned int DataWidth, unsigned int I2CSpeed, unsigned int Addr, unsigned int Data)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ReadI2C(unsigned int nChannel, unsigned int SlaveAddr, unsigned int AddrWidth, unsigned int DataWidth, unsigned int I2CSpeed, unsigned int Addr, unsigned int *data)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_QuerySensorInfo(unsigned int nChannel, MS_CAM_SENSORINFO *SensorInfo)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_GetIspRoot(unsigned int nChannel, char *pIspRoot, unsigned int u32MaxStrLen)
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

int MS_CAM_ISP_GetAeHwAvgStats(unsigned int nChannel, ISP_AE_HW_STATISTICS_t *pStats)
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

int MS_CAM_ISP_GetAwbHwAvgStats(unsigned int nChannel, ISP_AWB_HW_STATISTICS_t *pStats)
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

int MS_CAM_ISP_GetAwbHwAvgStatsShort(unsigned int nChannel, ISP_AWB_HW_STATISTICS_t *pStats)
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

int MS_CAM_ISP_GetHistoHwStats(unsigned int nChannel, ISP_HISTO_HW_STATISTICS_t *pStats, unsigned int nHistoSel)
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

int MS_CAM_ISP_GetRgbIrHistoHwStats(unsigned int nChannel, ISP_RGBIR_HISTO_HW_STATISTICS_t *pStats)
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

int MS_CAM_ISP_GetAeInitStatus(unsigned int nChannel, CusAeInitParam_t *pStatus)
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

int MS_CAM_ISP_GetAeStatus(unsigned int nChannel, CusAEInfo_t *pStatus)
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

int MS_CAM_ISP_SetAeParam(unsigned int nChannel, CusAEResult_t *pParam)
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

int MS_CAM_ISP_GetAwbStatus(unsigned int nChannel, CusAWBInfo_t *pStatus)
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

int MS_CAM_ISP_SetAwbParam(unsigned int nChannel, CusAWBResult_t *pParam)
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

int MS_CAM_ISP_SetCus3AEnable(unsigned int nChannel, Cus3AEnable_t *pParam)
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

int MS_CAM_ISP_GetFrameMetaInfo(unsigned int nChannel, MS_CAM_ISP_FRAME_META_INFO_T *pStatus)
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

int MS_CAM_ISP_ReadSensorData(unsigned int nChannel, CusSensorI2cParam *pParam)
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

int MS_CAM_ISP_WriteSensorData(unsigned int nChannel, CusSensorI2cParam *pParam)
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

int MS_CAM_ISP_SetEarlyAeDone(unsigned int nChannel, MS_CAM_EARLY_AE_DONE_T *ptCamEarlyAeDone)
{
    int iVar1;

    iVar1 = CameraSetEarlyAeDone(nChannel,ptCamEarlyAeDone);
    if (iVar1 == 0)
    {
        iVar1 = 0;
    }
    else
    {
        iVar1 = 5;
    }
    return iVar1;
}

int MS_CAM_ISP_SetAWBWindowBlockRange(unsigned int nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize)
{
    int iVar1;
    RECT_t stRect;

    memset(&stRect,0,0x10);
    stRect.x = (u32)pstAeAwbCropSize->u2CropX;
    stRect.y = (u32)pstAeAwbCropSize->u2CropY;
    stRect.w = (u32)pstAeAwbCropSize->u2CropW;
    stRect.h = (u32)pstAeAwbCropSize->u2CropH;
    iVar1 = CameraSetAwbWinBlockRange(nChannel,&stRect);
    return iVar1;
}

int MS_CAM_ISP_SetAwbWin(unsigned int nChannel, MS_AWB_WIN awb_win)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_GetAwbStats(unsigned int nChannel, MS_AWB_AVGS *stats)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_AwbStatsEnable(unsigned int nChannel, unsigned char enable)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_SetWhiteBalance(unsigned int nChannel, MS_CAM_WHITEBALCONTROLTYPE *WBType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_GetWhiteBalance(unsigned int nChannel, MS_CAM_WHITEBALCONTROLTYPE *WBType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_SetAEWindowBlockNumber(unsigned int nChannel, MS_CAM_AE_WIN_BLOCK_NUM eBlkNum)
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

inline int MS_CAM_ISP_GetAEWindowBlockNumber(unsigned int nChannel, MS_CAM_AE_WIN_BLOCK_NUM *eBlkNum)
{
    return 0;
}

int MS_CAM_ISP_SetAEWindowBlockRange(unsigned int nChannel, MS_CAM_AE_AWB_CROP_SIZE *pstAeAwbCropSize)
{
    int iVar1;
    RECT_t stRect;

    memset(&stRect,0,0x10);
    stRect.x = (u32)pstAeAwbCropSize->u2CropX;
    stRect.y = (u32)pstAeAwbCropSize->u2CropY;
    stRect.w = (u32)pstAeAwbCropSize->u2CropW;
    stRect.h = (u32)pstAeAwbCropSize->u2CropH;
    iVar1 = CameraSetAeWinBlockRange(nChannel,&stRect);
    return iVar1;
}

int MS_CAM_ISP_SetAeWin(unsigned int nChannel, MS_AE_WIN ae_win)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_GetAeStats(unsigned int nChannel, MS_AE_AVGS *stats)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_AeStatsEnable(unsigned int nChannel, unsigned char enable)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_SetExposure(unsigned int nChannel, MS_CAM_AE_EXPOSURECONTROLTYPE *ExposureType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_GetExposure(unsigned int nChannel, MS_CAM_AE_EXPOSURECONTROLTYPE *ExposureType)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

int MS_CAM_ISP_GetAEHWStats(unsigned int nChannel, void *pBuffer, unsigned int u4BuffSize)
{
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x2)
    {
        CamOsPrintf("[%s] - [ERROR] I5 API not support.\n",__FUNCTION__);
    }
    return 5;
}

inline int MS_CAM_ISP_SetHistogramWindow(unsigned int nChannel, const MS_CAM_AE_HIST_WIN *HistWin)
{
    CameraSetHistoWins(nChannel,HistWin);
    return 0;
}

inline int MS_CAM_ISP_GetHistogramWindow(unsigned int nChannel, MS_CAM_AE_HIST_WIN *HistWin)
{
    CameraGetHistoWins(nChannel,HistWin);
    return 0;
}

int MS_CAM_ISP_SetAWBSampling(unsigned int nChannel, const MS_AWB_Sample_t *data)
{
    CameraSetAwbWinBlock(nChannel,data->SizeX,data->SizeY,(u8)data->IncRatio);
    return 0;
}

int MS_CAM_ISP_GetAWBSampling(unsigned int nChannel, MS_AWB_Sample_t *data)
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

int MS_CAM_ISP_GetAfHwStats(unsigned int nChannel, ISP_AF_HW_STATSISTICS_t *AFInfo)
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

int MS_CAM_SetAFWindow(unsigned int nChannel, MS_CAM_AF_WIN AFWin, unsigned char Win_id)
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

inline int MS_CAM_GetAFWindow(unsigned int nChannel, MS_CAM_AF_WIN *AFWin, unsigned char Win_id)
{
    CameraGetAFWindow(nChannel,AFWin,Win_id);
    return 0;
}

inline int MS_CAM_SetAFFilter(unsigned int nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr)
{
    CameraSetAFFilterAttr(nChannel,AFAttr);
    return 0;
}

inline int MS_CAM_GetAFFilter(unsigned int nChannel, MS_CAM_AF_FILTER_ATTR *AFAttr)
{
    CameraGetAFFilterAttr(nChannel,AFAttr);
    return 0;
}

inline int MS_CAM_SetAFFilterSq(unsigned int nChannel, MS_CAM_AF_SILTER_SQ *data)
{
    CameraSetAFFilterSq(nChannel,data);
    return 0;
}

inline int MS_CAM_GetAFFilterSq(unsigned int nChannel, MS_CAM_AF_SILTER_SQ *data)
{
    CameraGetAFFilterSq(nChannel,data);
    return 0;
}

inline int MS_CAM_SetAFMode(unsigned int nChannel, MS_CAM_AF_ROI_MODE *data)
{
    CameraSetAF_ROI_Mode(nChannel,data);
    return 0;
}

inline int MS_CAM_GetAFMode(unsigned int nChannel, MS_CAM_AF_ROI_MODE *data)
{
    CameraGetAF_ROI_Mode(nChannel,data);
    return 0;
}

int MS_CAM_GetImageResolution(unsigned int nChannel, MS_CAM_IMAGE_RESOLUTION *data)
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

int MS_CAM_EnableISPOutImage(unsigned int nChannel, MS_CAM_ISP_OUT_IMAGE *data)
{
    s32 ret;

    if (data->u32physical_address == 0 || data->u32image_width == 0 || data->u32image_height == 0)
        return MS_CAM_ERR_NULL_PTR;

    CameraOS_MutexUnlock();

    CamOsPrintf("\n[MS_CAM_EnableISPOutImage] node = %d", data->u32Node);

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

inline int MS_CAM_GetISPOutImageCount(unsigned int nChannel, unsigned int *data)
{
    s32 ret;

    ret = CameraISP_ImageStoreGetCounter(nChannel, data);

    return ret;
}

int MS_CAM_CaptureHdrRawImage(unsigned int nChannel, MS_CAM_HDR_RAW_IMAGE *tHdrRawImage)
{
    s32 ret;

    if (tHdrRawImage->u32HdrRawPhysicalAddress == 0 || tHdrRawImage->u32HdrRawImageWidth == 0 || tHdrRawImage->u32HdrRawImageHeight == 0)
        return MS_CAM_ERR_NULL_PTR;

    if (tHdrRawImage->u32HdrRawEnable)
    {
        MS_CAM_CAPTURE_RAW_IMAGE tTempCapRawImage;

        tTempCapRawImage.u32Pipe = 1;
        tTempCapRawImage.u32RawPhysicalAddress = tHdrRawImage->u32HdrRawPhysicalAddress;
        CamOsPrintf("\n[%s] MIU = 0x%x", __FUNCTION__, tTempCapRawImage.u32RawPhysicalAddress);
        ret = MS_CAM_CaptureRawImage(nChannel, &tTempCapRawImage);
    }
    else
        ret = CameraIsp_CaptureHdrPipeRawImage(nChannel, 0, tHdrRawImage->u32HdrRawPhysicalAddress, tHdrRawImage->u32HdrRawImageWidth, tHdrRawImage->u32HdrRawImageHeight, tHdrRawImage->u32HdrRawPixelDepth);

    return ret;
}

int MS_CAM_CaptureRawImage(unsigned int nChannel, MS_CAM_CAPTURE_RAW_IMAGE *ptCapRawImage)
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

int MS_CAM_RegIspCmdFilter(IspCmdFilter_t *pCmdFilter)
{
    gCmdFilter.fpIspApiSet = pCmdFilter->fpIspApiSet;
    gCmdFilter.fpIspApiGet = pCmdFilter->fpIspApiGet;
    return 0;
}

#define ISPMID_API_SIZE_ERR(name, correct, input) \
    ISPMID_ERR("[ERROR - ISP API " name "] Structure size not match (correct,input) = (%5d,%5d)\n", correct, input)

int MS_CAM_IspApiSet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData)
{
    u32 uVar1;
    IqCfgHandle pIQHandle;
    char *pcVar2;
    int iVar3;
    AeHandle pAEHandle;
    u32 uVar4;
    AwbHandle pAWBHandle;
    IspMidChData_t *pIVar5;

    if ((gCmdFilter.fpIspApiSet != NULL) && (iVar3 = (*gCmdFilter.fpIspApiSet)(nChannel,nCtlID,nSize,pData), iVar3 != 0xf))
    {
        return iVar3;
    }
    if (nCtlID == 0x2e08)
    {
        CameraOS_MutexLock();
        if (nSize == 3)
        {
            iVar3 = MS_CAM_ISP_SetCus3AEnable(nChannel,pData);
        }
        else
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                CamOsPrintf("[ERROR - ISP API GET CUS_3A_ENABLE] Structure size not match (correct,input) = (%5d,%5d)\n" ,3,nSize);
            }
            iVar3 = 0xe;
        }
        CameraOS_MutexUnlock();
        return iVar3;
    }
    CameraOS_MutexLock();
    pIVar5 = g_tIspMidHandler.pChData[nChannel];
    if (pIVar5 == NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s][ERROR - ISP channel [%d] have NOT been created.\n",__FUNCTION__, nChannel);
        }
LAB_0003cf38:
        CameraOS_MutexUnlock();
        return 6;
    }
    pAEHandle = (pIVar5->tAe).hAe;
    pAWBHandle = (pIVar5->tAwb).hAwb;
    pIQHandle = pIVar5->tIq[pIVar5->ntIq_active_index].hIq;
    if ((((nCtlID - 0x1400 < 0x400) && (pAEHandle == (AeHandle)0x0)) || ((nCtlID - 0x1800 < 0x400 && (pAWBHandle == (AwbHandle)0x0)))) || (pIQHandle == (IqCfgHandle)0x0)) goto LAB_0003cf38;
    if ((nCtlID - 0x1000 < 0x1000) || (nCtlID - 0x2400 < 0xa00))
    {
        if ((g_nIspSkipFuncFlag & 0x20) == 0)
        {
            DrvAlgo_IF_ApiSet(nCtlID,pAEHandle,pAWBHandle,(AfHandle)0x0,pIQHandle,nSize,pData);
            iVar3 = 0;
            goto LAB_0003d266;
        }
LAB_0003d0ac:
        iVar3 = 0;
    }
    else
    {
        if (nCtlID == 0x2e12)
        {
            if (nSize == 10)
            {
                CameraSetHistoWins(nChannel,pData);
                goto LAB_0003d0ac;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                pcVar2 = "[ERROR - ISP API SET AE_HISTOGRAM_WINDOW] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                uVar4 = 10;
                goto LAB_0003d092;
            }
        }
        else if (nCtlID < 0x2e13)
        {
            if (nCtlID == 0x2e0c)
            {
                if (nSize == 0xc)
                {
                    iVar3 = MS_CAM_ISP_SetAWBSampling(nChannel,pData);
                    goto LAB_0003d266;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API SET AWB_SAMPLING] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                    uVar4 = 0xc;
                    goto LAB_0003d092;
                }
            }
            else if (nCtlID < 0x2e0d)
            {
                if (nCtlID == 0x2e0a)
                {
                    if (nSize == 0x18)
                    {
                        iVar3 = MS_CAM_ISP_SetAwbParam(nChannel,pData);
                        goto LAB_0003d266;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET CUS_AWB_SET_PARAM] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        goto LAB_0003d090;
                    }
                }
                else if (nCtlID < 0x2e0b)
                {
                    if (nCtlID != 0x2e06) goto LAB_0003d254;
                    if (nSize == 0x38)
                    {
                        iVar3 = MS_CAM_ISP_SetAeParam(nChannel,pData);
                        goto LAB_0003d266;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET CUS_AE_SET_PARAM] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        uVar4 = 0x38;
                        goto LAB_0003d092;
                    }
                }
                else
                {
                    if (nSize == 4)
                    {
                        iVar3 = MS_CAM_ISP_SetAEWindowBlockNumber(nChannel,*(MS_CAM_AE_WIN_BLOCK_NUM *)pData);
                        goto LAB_0003d266;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API SET AE_WINDOW_BLOCK_NUMBER] Structure size not match (correct,input) = (%5d,%5d)\n" ;
LAB_0003d246:
                        uVar4 = 4;
LAB_0003d092:
                        CamOsPrintf(pcVar2,uVar4,nSize);
                    }
                }
            }
            else if (nCtlID == 0x2e0f)
            {
                if (nSize == 0x54)
                {
                    CameraSetAFFilterAttr(nChannel,pData);
                    goto LAB_0003d0ac;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API SET AF_FILTER] Structure size not match (correct,input) = (%5d,%5d)\n";
LAB_0003d168:
                    uVar4 = 0x54;
                    goto LAB_0003d092;
                }
            }
            else if (nCtlID < 0x2e10)
            {
                if (nCtlID != 0x2e0e)
                {
LAB_0003d254:
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        CamOsPrintf("[ERROR - ISP API SET] Not support - Ctrl ID = %d\n",nCtlID);
                    }
                    iVar3 = 0xf;
                    goto LAB_0003d266;
                }
                if (nSize == 0x14)
                {
                    iVar3 = MS_CAM_SetAFWindow(nChannel,*(MS_CAM_AF_WIN *)((int)pData + 4),*(u8 *)pData);
                    goto LAB_0003d266;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API SET AF_WINDOW] Structure size not match (correct,input) = (%5d,%5d)\n";
                    goto LAB_0003d168;
                }
            }
            else if (nCtlID == 0x2e10)
            {
                if (nSize == 0x34)
                {
                    CameraSetAFFilterSq(nChannel,pData);
                    goto LAB_0003d0ac;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API SET AF_FILTER_SQ] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                    uVar4 = 0x34;
                    goto LAB_0003d092;
                }
            }
            else
            {
                if (nCtlID != 0x2e11) goto LAB_0003d254;
                if (nSize == 8)
                {
                    CameraSetAF_ROI_Mode(nChannel,pData);
                    goto LAB_0003d0ac;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API SET AF_MDOE] Structure size not match (correct,input) = (%5d,%5d)\n";
                    goto LAB_0003d0e0;
                }
            }
        }
        else if (nCtlID == 0x2e1f)
        {
            if (nSize == 8)
            {
                iVar3 = MS_CAM_ISP_SetAEWindowBlockRange(nChannel,pData);
                goto LAB_0003d266;
            }
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                pcVar2 = "[ERROR - ISP API SET AE_CROP_SIZE] Structure size not match (correct,input) = (%5d,%5d)\n";
LAB_0003d0e0:
                uVar4 = 8;
                goto LAB_0003d092;
            }
        }
        else
        {
            if (0x2e1f < nCtlID)
            {
                if (nCtlID == 0x3000)
                {
                    (pIVar5->tAe).tAeDbg.AE_DEBUG_LEVEL = *(int *)pData;
                }
                else
                {
                    if (nCtlID < 0x3001)
                    {
                        if (nCtlID != 0x2e20) goto LAB_0003d254;
                        if (nSize == 8)
                        {
                            iVar3 = MS_CAM_ISP_SetAWBWindowBlockRange(nChannel,pData);
                            goto LAB_0003d266;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            pcVar2 = "[ERROR - ISP API SET AWB_CROP_SIZE] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                            goto LAB_0003d0e0;
                        }
                        goto LAB_0003d098;
                    }
                    if (nCtlID == 0x3001)
                    {
                        (pIVar5->tAwb).tAwbDbg.AWB_DEBUG_LEVEL = *(int *)pData;
                    }
                    else
                    {
                        if (nCtlID != 0x3002) goto LAB_0003d254;
                        uVar1 = *(u32 *)pData;
                        if (100 < uVar1)
                        {
                            uVar1 = 100;
                        }
                        pIVar5->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames = uVar1;
                    }
                }
                goto LAB_0003d0ac;
            }
            if (nCtlID == 0x2e18)
            {
                if (nSize == 0x18)
                {
                    iVar3 = MS_CAM_ISP_WriteSensorData(nChannel,pData);
                    goto LAB_0003d266;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API ID_API_CUS_I2C_ACCESS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
LAB_0003d090:
                    uVar4 = 0x18;
                    goto LAB_0003d092;
                }
            }
            else if (nCtlID == 0x2e1b)
            {
                if (nSize == 4)
                {
                    iVar3 = MS_CAM_ISP_SetEarlyAeDone(nChannel,pData);
                    goto LAB_0003d266;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API SET AE_DONE_RATIO] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                    goto LAB_0003d246;
                }
            }
            else
            {
                if (nCtlID != 0x2e16) goto LAB_0003d254;
                if (nSize == 0x18)
                {
                    iVar3 = MS_CAM_CaptureHdrRawImage(nChannel,pData);
                    goto LAB_0003d266;
                }
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API SET HDR RAW IMAGE] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                    goto LAB_0003d090;
                }
            }
        }
LAB_0003d098:
        iVar3 = 0xe;
    }
LAB_0003d266:
    CameraOS_MutexUnlock();
    return iVar3;
}

int MS_CAM_IspApiGet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData)
{
    u32 uVar1;
    IqCfgHandle pIQHandle;
    char *pcVar2;
    int iVar3;
    AeHandle pAEHandle;
    u32 uVar4;
    AwbHandle pAWBHandle;
    IspMidChData_t *pIVar5;

    if ((gCmdFilter.fpIspApiGet != NULL) && (iVar3 = (*gCmdFilter.fpIspApiGet)(nChannel,nCtlID,nSize,pData), iVar3 != 0xf))
    {
        return iVar3;
    }
    if (nCtlID == 0x66)
    {
        CameraOS_MutexLock();
        if (nSize == 0x40)
        {
            iVar3 = MS_CAM_GetIspRoot(nChannel,pData,0x40);
        }
        else
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                CamOsPrintf("[ERROR - ISP API ID_API_COMMON_ISPROOT] Structure size not match (correct,input) = (%5d,%5d)\n" ,0x40,nSize);
            }
            iVar3 = 0xe;
        }
        CameraOS_MutexUnlock();
        return iVar3;
    }
    CameraOS_MutexLock();
    pIVar5 = g_tIspMidHandler.pChData[nChannel];
    if (pIVar5 == NULL)
    {
        if ((nCtlID != 0x1002) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        {
            CamOsPrintf("[%s][ERROR - ISP channel [%d] have NOT been created.\n",__FUNCTION__, nChannel);
        }
LAB_0003d306:
        CameraOS_MutexUnlock();
        return 6;
    }
    pAEHandle = (pIVar5->tAe).hAe;
    pAWBHandle = (pIVar5->tAwb).hAwb;
    pIQHandle = pIVar5->tIq[pIVar5->ntIq_active_index].hIq;
    if ((((nCtlID - 0x1400 < 0x400) && (pAEHandle == (AeHandle)0x0)) || ((nCtlID - 0x1800 < 0x400 && (pAWBHandle == (AwbHandle)0x0)))) || (pIQHandle == (IqCfgHandle)0x0)) goto LAB_0003d306;
    if ((nCtlID - 0x1000 < 0x1000) || (nCtlID - 0x2400 < 0xa00))
    {
        DrvAlgo_IF_ApiGet(nCtlID,pAEHandle,pAWBHandle,(AfHandle)0x0,pIQHandle,nSize,pData);
    }
    else
    {
        if (nCtlID != 0x2e11)
        {
            if (nCtlID < 0x2e12)
            {
                if (nCtlID == 0x2e09)
                {
                    if (nSize == 0x29)
                    {
                        iVar3 = MS_CAM_ISP_GetAwbStatus(nChannel,pData);
                        goto LAB_0003d7a8;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET CUS_AWB_GET_CUR_STATUS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        uVar4 = 0x29;
                        goto LAB_0003d4b0;
                    }
                }
                else if (nCtlID < 0x2e0a)
                {
                    if (nCtlID == 0x2e03)
                    {
                        if (nSize == 0x100)
                        {
                            uVar1 = 1;
LAB_0003d4da:
                            iVar3 = MS_CAM_ISP_GetHistoHwStats(nChannel,pData,uVar1);
                            goto LAB_0003d7a8;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            pcVar2 = "[ERROR - ISP API GET AE_HW_HISTO_1_STATS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
LAB_0003d4ac:
                            uVar4 = 0x100;
                            goto LAB_0003d4b0;
                        }
                    }
                    else if (nCtlID < 0x2e04)
                    {
                        if (nCtlID == 0x2e01)
                        {
                            if (nSize == 0xb408)
                            {
                                iVar3 = MS_CAM_ISP_GetAeHwAvgStats(nChannel,pData);
                                goto LAB_0003d7a8;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                pcVar2 = "[ERROR - ISP API GET AE_HW_AVG_STATS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                                uVar4 = 0xb408;
                                goto LAB_0003d4b0;
                            }
                        }
                        else
                        {
                            if (nCtlID != 0x2e02)
                            {
LAB_0003d790:
                                uVar1 = IspLogGetEn();
                                if ((int)(uVar1 << 0x1e) < 0)
                                {
                                    CamOsPrintf("[ERROR - ISP API GET] Not support - Ctrl ID = %d\n",nCtlID);
                                }
                                iVar3 = 0xf;
                                goto LAB_0003d7a8;
                            }
                            if (nSize == 0x100)
                            {
                                uVar1 = 0;
                                goto LAB_0003d4da;
                            }
                            uVar1 = IspLogGetEn();
                            if ((int)(uVar1 << 0x1e) < 0)
                            {
                                pcVar2 = "[ERROR - ISP API GET AE_HW_HISTO_0_STATS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                                goto LAB_0003d4ac;
                            }
                        }
                    }
                    else if (nCtlID == 0x2e05)
                    {
                        if (nSize == 0x41)
                        {
                            iVar3 = MS_CAM_ISP_GetAeStatus(nChannel,pData);
                            goto LAB_0003d7a8;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            pcVar2 = "[ERROR - ISP API GET CUS_AE_GET_CUR_STATUS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                            uVar4 = 0x41;
                            goto LAB_0003d4b0;
                        }
                    }
                    else
                    {
                        if (0x2e04 < nCtlID)
                        {
                            if (nCtlID == 0x2e07)
                            {
                                if (nSize == 0x8708)
                                {
                                    iVar3 = MS_CAM_ISP_GetAwbHwAvgStats(nChannel,pData);
                                    goto LAB_0003d7a8;
                                }
                                goto LAB_0003d4e8;
                            }
                            goto LAB_0003d790;
                        }
                        if (nSize == 0x6c)
                        {
                            iVar3 = MS_CAM_ISP_GetAeInitStatus(nChannel,pData);
                            goto LAB_0003d7a8;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            pcVar2 = "[ERROR - ISP API GET ID_API_CUS_AE_GET_INIT_STATUS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                            uVar4 = 0x6c;
                            goto LAB_0003d4b0;
                        }
                    }
                }
                else if (nCtlID == 0x2e0d)
                {
                    if (nSize == 0x1b00)
                    {
                        iVar3 = MS_CAM_ISP_GetAfHwStats(nChannel,pData);
                        goto LAB_0003d7a8;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET AF_QUERY_FOCUS_INFO] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        uVar4 = 0x1b00;
                        goto LAB_0003d4b0;
                    }
                }
                else if (nCtlID < 0x2e0e)
                {
                    if (nCtlID == 0x2e0b)
                    {
                        if (nSize == 4) goto LAB_0003d7a2;
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            pcVar2 = "[ERROR - ISP API SET AE_WINDOW_BLOCK_NUMBER] Structure size not match (correct,input) = (%5d,%5d)\n" ;
LAB_0003d710:
                            uVar4 = 4;
                            goto LAB_0003d4b0;
                        }
                    }
                    else
                    {
                        if (nCtlID != 0x2e0c) goto LAB_0003d790;
                        if (nSize == 0xc)
                        {
                            iVar3 = MS_CAM_ISP_GetAWBSampling(nChannel,pData);
                            goto LAB_0003d7a8;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            pcVar2 = "[ERROR - ISP API SET AWB_SAMPLING] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                            uVar4 = 0xc;
                            goto LAB_0003d4b0;
                        }
                    }
                }
                else if (nCtlID == 0x2e0f)
                {
                    if (nSize == 0x54)
                    {
                        CameraGetAFFilterAttr(nChannel,pData);
                        goto LAB_0003d7a2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET AF_FILTER] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        uVar4 = 0x54;
                        goto LAB_0003d4b0;
                    }
                }
                else if (nCtlID < 0x2e10)
                {
                    if (nSize == 0x14)
                    {
                        CameraGetAFWindow(nChannel,(MS_CAM_AF_WIN *)((int)pData + 4),*(u8 *)pData);
                        goto LAB_0003d7a2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET AF_WINDOW] Structure size not match (correct,input) = (%5d,%5d)\n" ;
LAB_0003d6b8:
                        uVar4 = 0x10;
                        goto LAB_0003d4b0;
                    }
                }
                else
                {
                    if (nSize == 0x34)
                    {
                        CameraGetAFFilterSq(nChannel,pData);
                        goto LAB_0003d7a2;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API SET AF_FILTER_SQ] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        uVar4 = 0x34;
LAB_0003d4b0:
                        CamOsPrintf(pcVar2,uVar4,nSize);
                    }
                }
            }
            else if (nCtlID == 0x2e19)
            {
                if (nSize == 0x8708)
                {
                    iVar3 = MS_CAM_ISP_GetAwbHwAvgStatsShort(nChannel,pData);
                    goto LAB_0003d7a8;
                }
LAB_0003d4e8:
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API GET AWB_HW_AVG_STATS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                    uVar4 = 0x8708;
                    goto LAB_0003d4b0;
                }
            }
            else if (nCtlID < 0x2e1a)
            {
                if (nCtlID == 0x2e14)
                {
                    if (nSize == 0x14)
                    {
                        iVar3 = MS_CAM_EnableISPOutImage(nChannel,pData);
                        goto LAB_0003d7a8;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET ISP_OUT] Structure size not match (correct,input) = (%5d,%5d)\n";
                        uVar4 = 0x14;
                        goto LAB_0003d4b0;
                    }
                }
                else if (nCtlID < 0x2e15)
                {
                    if (nCtlID == 0x2e12)
                    {
                        if (nSize == 10)
                        {
                            CameraGetHistoWins(nChannel,pData);
                            goto LAB_0003d7a2;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            pcVar2 = "[ERROR - ISP API SET AE_HISTOGRAM_WINDOW] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                            uVar4 = 10;
                            goto LAB_0003d4b0;
                        }
                    }
                    else
                    {
                        if (nCtlID != 0x2e13) goto LAB_0003d790;
                        if (nSize == 0x10)
                        {
                            iVar3 = MS_CAM_GetImageResolution(nChannel,pData);
                            goto LAB_0003d7a8;
                        }
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1e) < 0)
                        {
                            pcVar2 = "[ERROR - ISP API SET AF_MDOE] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                            goto LAB_0003d6b8;
                        }
                    }
                }
                else if (nCtlID == 0x2e17)
                {
                    if (nSize == 0x18)
                    {
                        iVar3 = MS_CAM_ISP_GetFrameMetaInfo(nChannel,pData);
                        goto LAB_0003d7a8;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API ID_API_CUS_FRAME_META_INFO] Structure size not match (correct,input) = (%5d,%5d)\n" ;
LAB_0003d782:
                        uVar4 = 0x18;
                        goto LAB_0003d4b0;
                    }
                }
                else if (nCtlID < 0x2e18)
                {
                    if (nCtlID != 0x2e15) goto LAB_0003d790;
                    if (nSize == 4)
                    {
                        iVar3 = CameraISP_ImageStoreGetCounter(nChannel,pData);
                        goto LAB_0003d7a8;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API SET AF_MDOE] Structure size not match (correct,input) = (%5d,%5d)\n";
                        goto LAB_0003d710;
                    }
                }
                else
                {
                    if (nSize == 0x18)
                    {
                        iVar3 = MS_CAM_ISP_ReadSensorData(nChannel,pData);
                        goto LAB_0003d7a8;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API ID_API_CUS_I2C_ACCESS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        goto LAB_0003d782;
                    }
                }
            }
            else if (nCtlID == 0x2e20)
            {
                if (nSize == 8) goto LAB_0003d7a2;
                uVar1 = IspLogGetEn();
                if ((int)(uVar1 << 0x1e) < 0)
                {
                    pcVar2 = "[ERROR - ISP API GET AWB_CROP_SIZE] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                    goto LAB_0003d752;
                }
            }
            else
            {
                if (0x2e20 < nCtlID)
                {
                    if (nCtlID == 0x3001)
                    {
                        iVar3 = (pIVar5->tAwb).tAwbDbg.AWB_DEBUG_LEVEL;
                    }
                    else if (nCtlID == 0x3002)
                    {
                        iVar3 = pIVar5->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames;
                    }
                    else
                    {
                        if (nCtlID != 0x3000) goto LAB_0003d790;
                        iVar3 = (pIVar5->tAe).tAeDbg.AE_DEBUG_LEVEL;
                    }
                    *(int *)pData = iVar3;
                    goto LAB_0003d7a2;
                }
                if (nCtlID == 0x2e1e)
                {
                    if (nSize == 0x200)
                    {
                        iVar3 = MS_CAM_ISP_GetRgbIrHistoHwStats(nChannel,pData);
                        goto LAB_0003d7a8;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET AE_HW_RGBIR_HISTO_STATS] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        uVar4 = 0x200;
                        goto LAB_0003d4b0;
                    }
                }
                else if (nCtlID < 0x2e1f)
                {
                    if (nCtlID != 0x2e1a) goto LAB_0003d790;
                    if (nSize == 8)
                    {
                        iVar3 = MS_CAM_CaptureRawImage(nChannel,pData);
                        goto LAB_0003d7a8;
                    }
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET CAPTURE_RAW_IMAGE] Structure size not match (correct,input) = (%5d,%5d)\n" ;
                        goto LAB_0003d752;
                    }
                }
                else
                {
                    if (nSize == 8) goto LAB_0003d7a2;
                    uVar1 = IspLogGetEn();
                    if ((int)(uVar1 << 0x1e) < 0)
                    {
                        pcVar2 = "[ERROR - ISP API GET AE_CROP_SIZE] Structure size not match (correct,input) = (%5d,%5d)\n" ;
LAB_0003d752:
                        uVar4 = 8;
                        goto LAB_0003d4b0;
                    }
                }
            }
LAB_0003d4b6:
            iVar3 = 0xe;
            goto LAB_0003d7a8;
        }
        if (nSize != 8)
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                pcVar2 = "[ERROR - ISP API SET AF_MDOE] Structure size not match (correct,input) = (%5d,%5d)\n";
                goto LAB_0003d752;
            }
            goto LAB_0003d4b6;
        }
        CameraGetAF_ROI_Mode(nChannel,pData);
    }
LAB_0003d7a2:
    iVar3 = 0;
LAB_0003d7a8:
    CameraOS_MutexUnlock();
    return iVar3;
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
