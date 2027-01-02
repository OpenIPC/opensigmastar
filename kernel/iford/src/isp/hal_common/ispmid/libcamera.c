#include <linux/string.h>
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../../common/hal_common/mhal_earlyinit_para.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../isplog.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "isp/mhal_vpe_isp.h"
#include "../libcamera.h"
#include "../libcamera_iq_struct.h"
#include "../mload_common.h"
#include "../iford/hal_mload.h"
#include "../mdrv_mload.h"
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
#include "../drv_isp_shadow.h"
#include "../iford/dbg_id.h"
#include "../drv_ms_rwcfg.h"
#include "../iq_utility.h"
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
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../isp_utility.h"
#include "../drv_isrcb.h"
#include "../../../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../../../vif/drv/pub/drv_vif_internal.h"
#include "vif/mi_vif_internal.h"
#include "../libcamera_private.h"
#include "../libcamera_module.h"
#include "isp/mi_isp_internal.h"
#include "../common_isp.h"
#include "../iford/iq_struct.h"
#include "../iford/iq_regset.h"
#include "../drv_cam_autoexposure_simple.h"
#include "../drv_cam_autowhitebalance_simple.h"
#include "../iford/hal_interrupt_handler.h"
MS_BOOL COMMON_ISP_SensorBindExist(MS_U32 nSensorID);
int COMMON_ISP_ProcFrameIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
MS_BOOL COMMON_ISP_IsSync3aMode(CameraChGroup_e eSync3aGroup);
MS_BOOL COMMON_ISP_IsSameSync3aGroup(CameraChGroup_e eSync3aGroup, CommonIspChData_t *pIspChData);
MS_BOOL COMMON_ISP_IsRealtimeMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput);
MS_BOOL COMMON_ISP_IsEnableHdrPipe(CameraMode_e eMode);
MS_U32 COMMON_ISP_GetVifChBySensorId(unsigned int nSensorId);
extern DrvIspHandle_t g_stDrvIspHnd[1];
extern IspMidSysInfo_t g_stCommonIspSysInfo;
int DRV_ISP_InsideLdcGetParamCur(DRV_ISP_HANDLE handle, IspInsideLdcParam_t *pstParam);
int DRV_ISP_DMA_SetSegEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn, MS_BOOL bForceRiuEn);
int DRV_ISP_DMA_SegRawFetchMode(DRV_ISP_HANDLE handle, u32 nSegId, u32 nEn);
MS_BOOL DRV_ISP_DMA_IsExtWdmaActEnable(DRV_ISP_HANDLE handle);

typedef enum
{
    eCameraIqGroup0_FS = 1,
    eCameraIqGroup0_FE = 2,
    eCameraIqSegment1 = 16,
    eCameraIqSegment2 = 32,
    eCameraIqSegment3 = 64,
    eCameraIqSegment4 = 128,
} CameraIqGroup_e;

int CameraSetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata);
int CameraGetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata);
static u16 _LIBCAMERA_IspMidReadResolutionId(void);
static void _LIBCAMERA_IspMidReadChipInfo(void);
void LIBCAMERA_IspMidSetHdrRingDivider(u32 nDevId, u32 nDiv);
u32 LIBCAMERA_IspMidGetHdrRingDivider(u32 nDevId);
u8 LIBCAMERA_IspMidIsFrameMode(CameraMode_e eMode);
u8 LIBCAMERA_IspMidIsHdrType(CameraHdrType_e eHdrType);
u8 LIBCAMERA_IspMidIsPost3dnr(CameraMode_e eMode, CameraHdrType_e eHdrType);
u8 LIBCAMERA_IspMidMaskIspInput(u32 nDevId, CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn);
void LIBCAMERA_CameraIspApplyIqShadow(DRV_ISP_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char nLoadAllMode, HalIspRegShadowPerFrame_t *pShdPerFrame);
void LIBCAMERA_CameraIspApplyIq(CommonIspDev_t *pIspMidHandler, u32 nChIndex, u32 nIqGroup, u32 utIq_index, u32 utIqPerFrame_index);
int LIBCAMERA_CameraIspApplyLastDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u32 nIqGroup);
int LIBCAMERA_CameraIspAlgoGetAeHdrModeBySensorGainShutter(u32 u32ae_gain_ctl_num, u32 u32ae_shutter_ctl_num, MS_U8 eRunningMode, MS_U8 *pu8hdr_mode);
int LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param);
int LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversion(u32 nVifCh, CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgo3aIqInit(CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgo3aIqDeInit(CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgoSnrEarlyInitParam(MasterEarlyInitParam_t *pstEarlyInitParam, CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspAlgoDoIq(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoDoIqPerFrame(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoRefreshIqGainData(CommonIspChData_t *pIspChData);
void LIBCAMERA_CameraIspSensorShutterGainCompensation(u32 nVifCh, CommonIspChData_t *pIspChData);
void LIBCAMERA_IspWqApplyIqShadow(void *pParam, u32 nIqGroup);
IspMidWorkResult_e LIBCAMERA_IspWqAddIqShadow(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, u32 nCameraShadowGroup);
void LIBCAMERA_IspWqApplyDGain(void *pParam, u32 nIqGroup);
void LIBCAMERA_IspWqApplyAwbGain(void *pParam, u32 nIqGroup);
IspMidWorkResult_e LIBCAMERA_IspWqAddDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup);
IspMidWorkResult_e LIBCAMERA_IspWqAddAwbGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup);
void IspMidWqApplyHdrRatio(void *pParam, u32 nIqGroup);
void LIBCAMERA_AddHdrRatioWorkQueue(u32 nSerialCh, CommonIspChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff);
void LIBCAMERA_IspWqApplySensorShutter(void *pParam, u32 nIqGroup);
void LIBCAMERA_IspWqApplySensorGain(void *pParam, u32 nIqGroup);
IspMidWorkResult_e LIBCAMERA_IspWqAddSensorShutterGain(u32 nVifCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff);
void LIBCAMERA_IspWqApplyAeOutputParam(void *pParam, u32 nIqGroup);
void LIBCAMERA_IspWqAddAeOutputParam(u32 nChSerialNum, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff);
void LIBCAMERA_IspSensorAeNotify(u32 nVifCh, CommonIspChData_t *pIspChData, SensorNotifyType_e eNofityFrameType);
int LIBCAMERA_CameraIspRawFetchGetPathByNode(CameraRawFetchNode_e eNode, u32 *pnRawFetchCh, EXTRDMA_PATH *peExtRdmaPath);
int LIBCAMERA_CameraIspRawFetchConfig(u32 nDevId, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int LIBCAMERA_CameraIspRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int LIBCAMERA_CameraIspRawFetchTrigger(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode);
int LIBCAMERA_CameraIspRawStoreConfig(u32 nDevId, CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg);
int LIBCAMERA_CameraIspRawStore(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);
int LIBCAMERA_CameraIspImageStoreGetResolution(u32 nDevId, u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth);
int LIBCAMERA_CameraIspImageStoreGetCounter(u32 nDevId, u32 u32Channel, u32 *pu32IspImageStoreCounter);
void LIBCAMERA_CameraIspImageStoreLineCntHitProc(void *pData, void *pParam);
int LIBCAMERA_CameraIspCaptureHdrPipeRawImage(u32 u32nChannel, u32 u32Enable, u32 u32PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth);
void LIBCAMERA_CameraIspCaptureHdrRawWdmaDoneProc(void *pData, void *pParam);
void LIBCAMERA_CameraIspCaptureRawWdmaDoneProc(void *pData, void *pParam);
int LIBCAMERA_CameraIspAlgoLoadIqFile(u32 nDevId, u32 nCh, void **hnd);
void LIBCAMERA_CameraIspAlgoUnloadIqFile(u32 nDevId, u32 nSensorId, void **hnd);
int LIBCAMERA_CameraIspCapture3aStatistic(u32 nDevId, u32 nCh, u32 u32BufType, void *pVirAddr);
int LIBCAMERA_CameraIspGetAeStats(u32 nDevId, int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int LIBCAMERA_CameraIspGetAwbStats(u32 nDevId, int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int LIBCAMERA_CameraIspGetHistoStats(u32 nDevId, int nCh, int nHistoSel, unsigned int nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspGetAfStats(u32 nDevId, int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num);
int LIBCAMERA_CameraIspGetRgbIrHistoStats(u32 nDevId, int nCh, unsigned int nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspGetVipHistoStats(u32 nDevId, int nCh, unsigned int nBufSize, u16 *pHisto);
int LIBCAMERA_CameraIspSetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);
int LIBCAMERA_CameraIspGetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data);
int LIBCAMERA_CameraIspSetAfBNR(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfBNR(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata);
int LIBCAMERA_CameraIspGetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata);
int LIBCAMERA_CameraIspSetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata);
int LIBCAMERA_CameraIspGetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata);
int LIBCAMERA_CameraIspSetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata);
int LIBCAMERA_CameraIspGetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata);
int LIBCAMERA_CameraIspSetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata);
int LIBCAMERA_CameraIspGetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata);
int LIBCAMERA_CameraIspSetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int LIBCAMERA_CameraIspGetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata);
int LIBCAMERA_CameraIspGetAfWinPixelCount(u32 nDevId, int nCh, MS_CAM_AF_WIN_PX_CNT_TYPE_t *pdata);
int LIBCAMERA_CameraIspSetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int LIBCAMERA_CameraIspGetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int LIBCAMERA_CameraIspSetAfFilterSq(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfFilterSq(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfPreFilter(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfPreFilter(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfFirFilter(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfFirFilter(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfYMap(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfYMap(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfLdg(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfLdg(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfPeakMode(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfPeakMode(u32 nDevId, int nCh, void *data);
int LIBCAMERA_CameraIspSetAfGMode(u32 nDevId, int nCh, const void *data);
int LIBCAMERA_CameraIspGetAfGMode(u32 nDevId, int nCh, void *data);
u32 _IspGetDelayValidStatsFrame(CommonIspChData_t *pChData);
int LIBCAMERA_CameraIspGetAeInitStatus(u32 nDevId, int nCh, CusAeInitParam_t *pStatus);
int LIBCAMERA_CameraIspGetAeCurStatus(u32 nDevId, int nCh, CusAEInfo_t *pStatus);
int LIBCAMERA_CameraIspSetAeParam(u32 nDevId, int nCh, CusAEResult_t *pInput);
int LIBCAMERA_CameraIspGetAwbCurStatus(u32 nDevId, int nCh, CusAWBInfo_t *pStatus);
int LIBCAMERA_CameraIspSetAwbParam(u32 nDevId, int nCh, CusAwbOutput_t *pParam);
int LIBCAMERA_CameraIspSetAeWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY);
int LIBCAMERA_CameraIspSetAeWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect);
int LIBCAMERA_CameraIspSetAwbWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio);
int LIBCAMERA_CameraIspSetAwbWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect);
int LIBCAMERA_CameraIspGetAwbWinBlock(u32 nDevId, int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio);
int LIBCAMERA_CameraIspSetHistoWins(u32 nDevId, int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin);
int LIBCAMERA_CameraIspGetHistoWins(u32 nDevId, int nCh, MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraSetEarlyAwbDone(u32 nDevId, u32 nCh, MS_CAM_EARLY_AWB_DONE_T *ptIspEarlyAwbDone);
int CameraSetAeStatsPostProcessing(u32 nDevId, int nCh, CameraAeStatsPostProcessing_e eAeStatsPostProcessing);
int CameraSetAwbStatsPostProcessing(u32 nDevId, int nCh, CameraAwbStatsPostProcessing_e eAwbStatsPostProcessing);
int LIBCAMERA_CameraIspGetAfCurStatus(u32 nDevId, int nCh, CusAFInfo_t *pStatus);
int LIBCAMERA_CameraIspSetAfParam(u32 nDevId, int nCh, CusAfResult_t *pInput);
int LIBCAMERA_CameraIspGetInputSize(u32 nDevId, int nCh, MS_CAM_AE_AWB_CROP_SIZE *pSize);
int LIBCAMERA_CameraIspSetAeOpMode(u32 nDevId, int nCh, CusAeOpMode_e eAeOpMode);
int LIBCAMERA_CameraIspGetDoAeCount(u32 nDevId, int nCh, MS_U32 *puDoAeCount);
int LIBCAMERA_CameraIspGetIqSize(u32 uDevId, u32 uChnId, MS_U32 *pu32IqSize);
int LIBCAMERA_CameraReadIqDataToUpperLayer(u32 uDevId, u32 uChnId, void *pIqDataBufferFromUpper);
int LIBCAMERA_CameraIspSensorI2cRead(u32 nDevId, unsigned int nCh, CusSensorI2cParam_t *ptI2cParam);
int LIBCAMERA_CameraIspSensorI2cWrite(u32 nDevId, unsigned int nCh, CusSensorI2cParam_t *ptI2cParam);
void CameraDebugSetSensorFPS(u32 nSnrId, u32 nVifCh, unsigned int nFps);
void CameraDebugSetControlFlag(u32 nDevId, int nCh, u32 nItem, unsigned char bEn);
void CameraDebugAE(u32 nDevId, int nCh, int cmd, int val);
void CameraDebugAWB(u32 nDevId, int nCh, int cmd, int val);
void CameraDebugAF(int nCh, int cmd, int val);
void CameraDebugIQ(u32 nDevId, int nCh, int cmd, int val);
unsigned int CameraIsp_GetVifHdrChOffset(void);
void LIBCAMERA_CmdqRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
void LIBCAMERA_CmdqRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
unsigned int LIBCAMERA_CmdqRegWMaskMulti(unsigned int nDevId, struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
int LIBCAMERA_CmdqPollWait(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int uMask, unsigned int u32TimeNs);
void LIBCAMERA_CmdqDelay(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uTimeNs);
void LIBCAMERA_CmdqBufModeRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
void LIBCAMERA_CmdqBufModeRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
unsigned int LIBCAMERA_CmdqBufModeRegWMaskMulti(unsigned int nDevId, struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
static s32 _LIBCAMERA_IspMidMemAlloc(u32 nDevId, u8 *pu8Name, u32 nSize, u64 *pPtr);
static s32 _LIBCAMERA_IspMidMemFree(u32 nDevId, u64 u64MiuAddr);
static void *_LIBCAMERA_IspMidMemMap(u64 u64MiuAddr, u32 u32Size, u8 bCache);
static void _LIBCAMERA_IspMidMemUnmap(void *pVirtAddr);
static s32 _LIBCAMERA_IspMidMemFlushCache(void *pVirtAddr, u32 u32Size);
void CameraOS_MutexLock(u32 nDevId);
void CameraOS_MutexUnlock(u32 nDevId);
void LIBCAMERA_IspMidEarlyInit(void);
void LIBCAMERA_IspMidFinalRelease(void);

u16 g_Ispmid_globallock_Inited[1];
IspAlgoInputHandle g_stIspAlgoInputHnd[1];
ChipInfo_t g_stChipInfo;
static u32 g_nHdrRingDivider[1] = {4};
int LIBCAMERA_ImageStoreEnable(u32 nDevId, u32 nCh, MS_CAM_ISP_OUT_IMAGE *data);
int LIBCAMERA_ConfigCaptureStart(CommonIspChData_t *pIspChData);
int LIBCAMERA_ConfigCaptureEnd(CommonIspChData_t *pIspChData);

void LIBCAMERA_IspMidSetHdrRingDivider(u32 nDevId, u32 nDiv)
{

    if (nDiv)
    {
        g_nHdrRingDivider[nDevId] = nDiv;
    }
    if (IspLogGetEn() & 1)
    {
        CamOsPrintf("[%s][%d] HDR Ring Divider = %d\n", __FUNCTION__, nDevId,
                    g_nHdrRingDivider[nDevId]);
        return;
    }
}

u32 LIBCAMERA_IspMidGetHdrRingDivider(u32 nDevId)
{
    u32 u32Val;

    u32Val = g_nHdrRingDivider[nDevId];
    if (!u32Val)
    {
        u32Val = 4;
    }
    return u32Val;
}

u8 LIBCAMERA_IspMidIsFrameMode(CameraMode_e eMode)
{
    if (eFrameModeHDR < eMode)
        return eMode - eFrameModeYUV < 3;
    return eRealTimeModeHDR < eMode;
}

int CameraSetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata)
{
    MS_BOOL MVar1;
    u8 uVar2;
    DrvIspHandle_t *handle;
    u32 uVar3;
    int iVar4;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    handle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pdata != NULL)) && (v3 != NULL)) && (handle != NULL))
    {
        v3->_stIspCfgAttr.histoSource.select = *pdata;
        MVar1 = v3->_bIspChnEn;
        if (MVar1 == 0)
            v3->_stIspCfgAttr.histoSource.dirty = 1;
        uVar2 = LIBCAMERA_IspMidIsFrameMode(v3->_eIspRunMode);
        if (uVar2 == 0)
        {
            if (MVar1 != 0)
            {
                iVar4 = DrvIspSetHistoSource(handle,(u8 *)pdata);
                return iVar4;
            }
            iVar4 = 0;
        }
        else
            iVar4 = 0;
    }
    else
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n","CameraSetHISTO_Source",nDevId, nCh,v3);
        iVar4 = -1;
    }
    return iVar4;
}

u8 LIBCAMERA_IspMidIsHdrType(CameraHdrType_e eHdrType)
{
    u8 nRet = 0;

    if ((eHdrType == eCameraHDRType_VC) || (eHdrType == eCameraHDRType_DOL) || (eHdrType == eCameraHDRType_EMB) || (eHdrType == eCameraHDRType_LI) || (eHdrType == eCameraHDRType_DCG))
        nRet = 1;

    return nRet;
}

u8 LIBCAMERA_IspMidIsPost3dnr(CameraMode_e eMode, CameraHdrType_e eHdrType)
{
    MS_BOOL MVar1;
    u8 uVar2;
    int iVar3;
    MI_BOOL bVar4;

    iVar3 = DRV_ISP_IsHwPost3dnr();
    if ((iVar3 == 0) && (MVar1 = COMMON_ISP_IsEnableHdrPipe(eMode), MVar1 == 0))
    {
        uVar2 = LIBCAMERA_IspMidIsHdrType(eHdrType);
        bVar4 = uVar2 != 0;
    }
    else
        bVar4 = 1;
    return bVar4;
}

u8 LIBCAMERA_IspMidMaskIspInput(u32 nDevId, CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn)
{
    u8 uVar1;
    MS_BOOL MVar2;
    DRV_ISP_HANDLE handle;
    u32 uVar3;

    handle = DRV_ISP_GetHandle(nDevId);
    if ((handle == (DRV_ISP_HANDLE)0x0) || ((int)(g_nIspDbgSkipFuncFlag << 0xe) < 0))
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = LIBCAMERA_IspMidIsFrameMode(eRunningMode);
        if ((uVar1 == 0) && (MVar2 = COMMON_ISP_IsEnableHdrPipe(eRunningMode), MVar2 != 0))
            DRV_ISP_SetIspInputMask(handle,nPipe + 1,(u32)u8MaskEn,1,0);
        uVar3 = DRV_ISP_SetIspInputMask(handle,nPipe,(u32)u8MaskEn,1,0);
        uVar1 = (u8)uVar3;
    }
    return uVar1;
}

void LIBCAMERA_CameraIspApplyIqShadow(DRV_ISP_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char nLoadAllMode, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    ISP_SHAD_ENUM BlkInd;
    u8 *pu8Val;
    MS_BOOL bVal;

    ISPMID_SHD("IspShadow apply\n");
    BlkInd = SHAD_DECOMP;
    pu8Val = pIspShd->dirty;
    do
    {
        if (((nLoadAllMode & 1) != 0) || (*pu8Val != 0))
        {
            if (BlkInd == SHAD_WDRTBL)
            {
                bVal = eIqGroup == eCameraIqGroup0_FS;
            }
            else
            {
                bVal = eIqGroup == eCameraIqGroup0_FE;
            }
            if (!bVal)
            {
                DRV_ISP_ApplyShadow(handle, &pIspShd->Shd, pShdPerFrame, BlkInd);
                *pu8Val = 0;
                ISPMID_SHD("IspReg apply ID=%d\n", BlkInd);
            }
        }
        BlkInd += SHAD_NR3D;
        pu8Val++;
    } while (BlkInd != E_SHAD_ISP_BLKMAX);
}

void LIBCAMERA_CameraIspApplyIq(CommonIspDev_t *pIspMidHandler, u32 nChIndex, u32 nIqGroup, u32 utIq_index, u32 utIqPerFrame_index)
{
    MS_U16 MVar1;
    u8 uVar2;
    u32 uVar3;
    DRV_ISP_HANDLE handle;
    int iVar4;
    u32 *puVar5;
    MloadCmdqIf_t *pCmdqIF;
    u32 nMloadIdActType;
    CommonIspChData_t *pIspChData;
    MI_BOOL nLoadAllMode;

    pIspChData = pIspMidHandler->_pIspChDatas[nChIndex];
    if ((pIspChData == NULL) || (pIspChData->_bIspChnEn == 0))
    {
        uVar3 = IspLogGetEn();
        if (-1 < (int)(uVar3 << 0x1e))
            return;
        CamOsPrintf("%s, line:%d error! nCh %d\n","LIBCAMERA_CameraIspApplyIq",0x221,nChIndex);
        return;
    }
    handle = DRV_ISP_GetHandle(pIspChData->_uIspDevId);
    if (handle == (DRV_ISP_HANDLE)0x0)
    {
        uVar3 = IspLogGetEn();
        if (-1 < (int)(uVar3 << 0x1e))
            return;
        CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_CameraIspApplyIq",0x22a);
        return;
    }
    uVar2 = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
    nLoadAllMode = uVar2 == 1;
    if (nIqGroup == 1)
    {
        pIspChData->nIspApplyIqResultFS = 0;
        pIspChData->u32ApplyIQFsCnt = pIspChData->u32ApplyIQFsCnt + 1;
        MVar1 = pIspChData->IqNE0.dummy2;
        if ((pIspChData->_uIspCtrlFlag & 3) == 0)
        {
            if (MVar1 != 0xdb)
                COMMON_ISP_ApplyBypassMode(pIspChData,1);
        }
        else if (MVar1 != 0xdb)
            LIBCAMERA_CameraIspApplyIqShadow(handle,&pIspChData->tIq[utIq_index].tIqOutput.tIsp,eCameraIqGroup0_FS,nLoadAllMode, pIspChData->tIqShdPerFrame + utIqPerFrame_index);
    }
    else
    {
        if ((nIqGroup & 0xf0) != 0)
        {
            pIspChData->nIspApplyIqResultFS = 0;
            pIspChData->u32ApplyIQFsCnt = pIspChData->u32ApplyIQFsCnt + 1;
            if (((pIspChData->_uIspCtrlFlag & 3) != 0) && (pIspChData->IqNE0.dummy2 != 0xdb))
            {
                if ((int)(nIqGroup << 0x1b) < 0)
                    LIBCAMERA_CameraIspApplyIqShadow(handle,&pIspChData->tIq[utIq_index].tIqOutput.tIsp,eCameraIqSegment1, nLoadAllMode,pIspChData->tIqShdPerFrame + utIqPerFrame_index);
                if ((int)(nIqGroup << 0x1a) < 0)
                    LIBCAMERA_CameraIspApplyIqShadow(handle,&pIspChData->tIq[utIq_index].tIqOutput.tIsp,eCameraIqSegment2, nLoadAllMode,pIspChData->tIqShdPerFrame + utIqPerFrame_index);
                if ((int)(nIqGroup << 0x19) < 0)
                    LIBCAMERA_CameraIspApplyIqShadow(handle,&pIspChData->tIq[utIq_index].tIqOutput.tIsp,eCameraIqSegment3, nLoadAllMode,pIspChData->tIqShdPerFrame + utIqPerFrame_index);
                if ((int)(nIqGroup << 0x18) < 0)
                    LIBCAMERA_CameraIspApplyIqShadow(handle,&pIspChData->tIq[utIq_index].tIqOutput.tIsp,eCameraIqSegment4, nLoadAllMode,pIspChData->tIqShdPerFrame + utIqPerFrame_index);
            }
        }
        if ((nIqGroup & 0xf1) == 0)
            return;
    }
    if ((((pIspChData->_uIspCtrlFlag & 0xc) == 0) || (pIspChData->IqNE0.dummy2 == 0xdb)) || (nIqGroup == 0x10))
    {
        pIspChData->nIspMloadFireResult = -1;
        return;
    }
    pCmdqIF = NULL;
    if (pIspMidHandler->stIspRegCmdqIf.RegWM != NULL)
        pCmdqIF = &pIspMidHandler->stIspRegCmdqIf;
    if (uVar2 == 1)
    {
        if ((int)(nIqGroup << 0x1f) < 0)
        {
            if (pIspChData->nIspMloadFireResult != -1)
                goto LAB_60028a9e;
            nMloadIdActType = 0x81;
            puVar5 = &pIspChData->_uIspDevId + utIqPerFrame_index * 0xc34;
        }
        else
        {
            if ((nIqGroup & 0xe0) == 0)
                goto LAB_60028a9e;
            puVar5 = &pIspChData->_uIspDevId + utIqPerFrame_index * 0xc34;
            nMloadIdActType = (nIqGroup & 0xe0) << 4 | 1;
        }
    }
    else
    {
        nMloadIdActType = 1;
        puVar5 = &pIspChData->_uIspDevId + utIqPerFrame_index * 0xc34;
    }
    iVar4 = IspMloadCombieSet(pIspChData->_hIspMloadHnd,(DrvMloadShd_t *)(puVar5 + 0x9188),pCmdqIF, nMloadIdActType);
    pIspChData->nIspMloadFireResult = iVar4;
LAB_60028a9e:
    if (pIspChData->nIspMloadFireResult == 0)
    {
        pIspChData->u32MloadProcCnt = pIspChData->u32MloadProcCnt + 1;
    }
    else if (uVar2 == 1)
        pIspChData->u32MloadLostCnt = pIspChData->u32MloadLostCnt + 1;
}

int LIBCAMERA_CameraIspAlgoGetAeHdrModeBySensorGainShutter(u32 u32ae_gain_ctl_num, u32 u32ae_shutter_ctl_num, MS_U8 eRunningMode, MS_U8 *pu8hdr_mode)
{
    MS_BOOL MVar1;
    MS_U8 MVar2;

    MVar1 = COMMON_ISP_IsEnableHdrPipe((u32)eRunningMode);
    if (MVar1 == 0)
    {
        *pu8hdr_mode = 0;
    }
    else if (u32ae_gain_ctl_num == 1)
    {
        if (u32ae_shutter_ctl_num == 2)
            *pu8hdr_mode = 2;
    }
    else
    {
        if (u32ae_gain_ctl_num == 2)
        {
            if (u32ae_shutter_ctl_num == 1)
            {
                MVar2 = 3;
            }
            else
            {
                if (u32ae_shutter_ctl_num != 2)
                    return 0;
                MVar2 = 1;
            }
        }
        else
        {
            if (u32ae_gain_ctl_num != 3)
                return 0;
            if (u32ae_shutter_ctl_num != 3)
                return 0;
            MVar2 = 4;
        }
        *pu8hdr_mode = MVar2;
    }
    return 0;
}

int LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;

    uVar3 = input_param->Shutter;
    if (input_param->HDRMode == 0)
    {
        output_param->Shutter = uVar3;
        output_param->SensorGain = input_param->SensorGain;
    }
    else
    {
        uVar1 = input_param->MinLongShutter;
        if ((input_param->MinLongShutter <= uVar3) && (uVar1 = input_param->MaxLongShutter, uVar3 <= input_param->MaxLongShutter))
            uVar1 = uVar3;
        output_param->Shutter = uVar1;
        uVar1 = ((u32)(uVar1 << 10) / (u32)(input_param->HDRExpRatio));
        uVar3 = input_param->MinShortShutter;
        if ((input_param->MinShortShutter <= uVar1) && (uVar3 = input_param->MaxShortShutter, uVar1 <= input_param->MaxShortShutter))
            uVar3 = uVar1;
        output_param->ShutterHDR = uVar3;
        uVar1 = input_param->Shutter;
        uVar3 = input_param->MaxLongShutter;
        uVar2 = input_param->SensorGain;
        if ((uVar3 < uVar1) || (uVar3 = input_param->MinLongShutter, uVar1 < uVar3))
            uVar2 = ((u32)(uVar1 * uVar2) / (u32)(uVar3));
        output_param->SensorGain = uVar2;
        uVar1 = output_param->SensorGain;
        uVar3 = input_param->MinLongSensorGain;
        if ((input_param->MinLongSensorGain <= uVar1) && (uVar3 = input_param->MaxLongSensorGain, uVar1 <= input_param->MaxLongSensorGain))
            uVar3 = uVar1;
        output_param->SensorGain = uVar3;
        output_param->SensorGainHDR = uVar3;
    }
    return 0;
}

void LIBCAMERA_CameraIspAlgoSnrEarlyInitParam(MasterEarlyInitParam_t *pstEarlyInitParam, CommonIspChData_t *pIspChData)
{
    u32 uVar1;
    u16 uVar2;

    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("\n---------=========Fps = %lu",(u32)pstEarlyInitParam->u16SnrEarlyFps);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("\n---------=========Flicker = %lu",(u32)pstEarlyInitParam->u16SnrEarlyFlicker);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("\n---------=========Shutter = %lu",pstEarlyInitParam->u32SnrEarlyShutter);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("\n---------=========Gain = %lu",pstEarlyInitParam->u32SnrEarlyGainX1024);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("\n---------=========Dgain = %lu",pstEarlyInitParam->u32SnrEarlyDGain);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("\n---------=========AWB R = %lu",(u32)pstEarlyInitParam->u16SnrEarlyAwbRGain);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("\n---------=========AWB G = %lu",(u32)pstEarlyInitParam->u16SnrEarlyAwbGGain);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("\n---------=========AWB B = %lu",(u32)pstEarlyInitParam->u16SnrEarlyAwbBGain);
    if (pstEarlyInitParam->u32SnrEarlyShutter - 1 < 1000000)
        pIspChData->tAe.tAeOutput.Shutter = pstEarlyInitParam->u32SnrEarlyShutter;
    if (pstEarlyInitParam->u32SnrEarlyGainX1024 - 0x400 < 0x3ffc01)
        pIspChData->tAe.tAeOutput.SensorGain = pstEarlyInitParam->u32SnrEarlyGainX1024;
    if (pstEarlyInitParam->u32SnrEarlyDGain - 0x400 < 0xffc01)
        pIspChData->tAe.tAeOutput.IspGain = pstEarlyInitParam->u32SnrEarlyDGain;
    if (pstEarlyInitParam->u32SnrEarlyShutterShort - 1 < 1000000)
        pIspChData->tAe.tAeOutput.ShutterHDR = pstEarlyInitParam->u32SnrEarlyShutterShort;
    if (pstEarlyInitParam->u32SnrEarlyGainX1024Short - 0x400 < 0x3ffc01)
        pIspChData->tAe.tAeOutput.SensorGainHDR = pstEarlyInitParam->u32SnrEarlyGainX1024Short;
    if (pstEarlyInitParam->u32SnrEarlyDGainShort - 0x400 < 0xffc01)
        pIspChData->tAe.tAeOutput.IspGainHDR = pstEarlyInitParam->u32SnrEarlyDGainShort;
    if (((pstEarlyInitParam->u16SnrEarlyAwbRGain - 0x400U < 0x1c00) && (pstEarlyInitParam->u16SnrEarlyAwbGGain - 0x400U < 0x1c00)) && (pstEarlyInitParam->u16SnrEarlyAwbBGain - 0x400U < 0x1c00))
    {
        pIspChData->tAwb.tAwbOutput.tGain.nRgain = pstEarlyInitParam->u16SnrEarlyAwbRGain;
        uVar2 = pstEarlyInitParam->u16SnrEarlyAwbGGain;
        pIspChData->tAwb.tAwbOutput.tGain.nGrgain = uVar2;
        pIspChData->tAwb.tAwbOutput.tGain.nGbgain = uVar2;
        uVar2 = pstEarlyInitParam->u16SnrEarlyAwbBGain;
    }
    else
    {
        uVar2 = 0x400;
        pIspChData->tAwb.tAwbOutput.tGain.nRgain = 0x400;
        pIspChData->tAwb.tAwbOutput.tGain.nGrgain = 0x400;
        pIspChData->tAwb.tAwbOutput.tGain.nGbgain = 0x400;
    }
    pIspChData->tAwb.tAwbOutput.tGain.nBgain = uVar2;
    pIspChData->tAe.tAeOutput.FNx10 = 0x10;
}

void LIBCAMERA_CameraIspAlgoRefreshIqGainData(CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    u32 *puVar4;
    u32 uVar5;
    MS_U32 MVar6;

    if (pIspChData == NULL)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch data:NULL\n","LIBCAMERA_CameraIspAlgoRefreshIqGainData");
            return;
        }
    }
    else
    {
        uVar5 = pIspChData->_uIspIqActIndex;
        MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
        if (MVar1 == 0)
        {
            MVar6 = pIspChData->tAe.tAeOutput.IspGain;
            if (pIspChData->tIq[uVar5].tIqOutput.nISPPosition == 1)
            {
                pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.isp_gain_p0 = 0x400;
                pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.isp_gain_post = MVar6;
            }
            else
            {
                pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.isp_gain_p0 = MVar6;
                pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.isp_gain_post = 0x400;
            }
            puVar4 = &pIspChData->_uIspDevId + uVar5 * 0x2240;
            iVar3 = 0x46dc;
        }
        else
        {
            puVar4 = &pIspChData->_uIspDevId + uVar5 * 0x2240;
            puVar4[0x11b6] = pIspChData->tAe.tAeOutput.IspGainHDR;
            puVar4[0x11b7] = pIspChData->tAe.tAeOutput.IspGain;
            iVar3 = 0x46e0;
        }
        *(u32 *)((int)puVar4 + iVar3) = 0x400;
    }
}

void LIBCAMERA_CameraIspSensorShutterGainCompensation(u32 nVifCh, CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    MI_U32 b;
    MI_U32 b_00;
    MS_U32 MVar2;
    u32 uVar3;
    u32 uVar4;
    MS_U32 MVar5;
    MI_U32 b_01;
    MI_U32 b_02;
    u32 local_2c;

    local_2c = pIspChData->tAe.tAeOutput.IspGainHDR;
    b_01 = pIspChData->tAe.tAeOutput.ShutterHDR;
    b_02 = pIspChData->tAe.tAeOutput.SensorGainHDR;
    uVar4 = pIspChData->tAe.tAeOutput.IspGain;
    MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
    if (MVar1 == 0)
    {
        b = g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryGain (nVifCh,pIspChData->tAe.tAeOutput.SensorGain);
        b_00 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryShutter (nVifCh,pIspChData->tAe.tAeOutput.Shutter);
    }
    else
    {
        b = g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryGain (nVifCh + 1,pIspChData->tAe.tAeOutput.SensorGain);
        b_00 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryShutter (nVifCh + 1,pIspChData->tAe.tAeOutput.Shutter);
        b_02 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryGain (nVifCh,pIspChData->tAe.tAeOutput.SensorGainHDR);
        b_01 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryShutter (nVifCh,pIspChData->tAe.tAeOutput.ShutterHDR);
    }
    MVar5 = pIspChData->tAe.tAeOutput.ShutterHDR;
    MVar2 = pIspChData->tAe.tAeOutput.SensorGainHDR;
    if ((MVar2 != b_02) || (b_01 != MVar5))
    {
        uVar3 = ((u32)(MVar2 * local_2c) / (u32)(b_02));
        local_2c = ((u32)(MVar5 * uVar3) / (u32)(b_01));
    }
    MVar5 = pIspChData->tAe.tAeOutput.Shutter;
    MVar2 = pIspChData->tAe.tAeOutput.SensorGain;
    if ((MVar2 != b) || (b_00 != MVar5))
    {
        uVar4 = ((u32)(uVar4 * MVar2) / (u32)(b));
        uVar4 = ((u32)(MVar5 * uVar4) / (u32)(b_00));
    }
    pIspChData->tAe.tAeOutput.SensorGain = b;
    if (uVar4 < 0x400)
        uVar4 = 0x400;
    pIspChData->tAe.tAeOutput.SensorGainHDR = b_02;
    if (local_2c < 0x400)
        local_2c = 0x400;
    pIspChData->tAe.tAeOutput.Shutter = b_00;
    pIspChData->tAe.tAeOutput.ShutterHDR = b_01;
    pIspChData->tAe.tAeOutput.IspGain = uVar4;
    pIspChData->tAe.tAeOutput.IspGainHDR = local_2c;
}

IspMidWorkResult_e LIBCAMERA_IspWqAddIqShadow(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, u32 nCameraShadowGroup)
{
    u8 bIsFrameMode;
    IspMidWorkResult_e stIspMidWorkResulte;
    IspMidWorkParam_t stIspMidWorkParam;

    stIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
    stIspMidWorkParam.RdmaParam_t.uBufSize = nCameraShadowGroup;
    stIspMidWorkParam.SensorParam_t.uGain = pIspChData->_uIspIqActIndex;
    stIspMidWorkParam.SensorParam_t.uShutter = pIspChData->_uIspIqPerFrameActIndex;
    stIspMidWorkParam.SensorParam_t.uCH = nSerialCh;
    if (nCameraShadowGroup == 1)
    {
        bIsFrameMode = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
        stIspMidWorkResulte = IspMidWorkAdd(&pIspChData->_stIspIqWQ, uFrameID + u32IspShadowFrmCntDiff,
                                            LIBCAMERA_IspWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &stIspMidWorkParam, "IqSG0FS", (u32)bIsFrameMode | u32IspShadowFrmCntDiff << 0x10);
    }
    else
    {
        stIspMidWorkResulte = ISPMID_WORK_OK;
    }
    return stIspMidWorkResulte;
}

IspMidWorkResult_e LIBCAMERA_IspWqAddDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup)
{
    u8 bVar1;
    u32 uVar2;
    IspMidWorkResult_e IVar3;
    u32 uVar4;
    IspMidWorkParam_t tIspMidWorkParam;

    if ((pIspChData == NULL) || (pIspChData->_bIspChnEn == 0))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("\0013%s channel %u not exist\n","LIBCAMERA_IspWqAddDGain",nSerialCh);
        IVar3 = ISPMID_WORK_FAIL;
    }
    else if (pIspChData->IqNE0.dummy2 == 0xdb)
    {
        IVar3 = ISPMID_WORK_OK;
    }
    else
    {
        bVar1 = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
        uVar4 = pIspChData->_uIspIqActIndex;
        tIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
        tIspMidWorkParam.SensorParam_t.uGain = nCameraShadowGroup;
        tIspMidWorkParam.SensorParam_t.uCH = nSerialCh;
        CamOsMemcpy(tIspMidWorkParam.IspParam_t.data + 0x2c, &pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.isp_gain_p0,4);
        CamOsMemcpy(tIspMidWorkParam.IspParam_t.data + 0x30, &pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.isp_gain_p1,4);
        CamOsMemcpy(tIspMidWorkParam.IspParam_t.data + 0x34, &pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.isp_gain_post,4);
        IVar3 = IspMidWorkAdd(&pIspChData->_stIspIqWQ,uFrameID + u32Dgain_Frm_Cnt_Diff, LIBCAMERA_IspWqApplyDGain,ISPMID_WORK_PARAM_TYPE_DGAIN,&tIspMidWorkParam, "DGain",(u32)bVar1 | u32Dgain_Frm_Cnt_Diff << 0x10);
    }
    return IVar3;
}

IspMidWorkResult_e LIBCAMERA_IspWqAddSensorShutterGain(u32 nVifCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff)
{
    u8 bVar1;
    MS_BOOL MVar2;
    u32 uVar3;
    IspMidWorkResult_e IVar4;
    IspMidWorkResult_e IVar5;
    IspMidWorkResult_e IVar6;
    IspRunMode_e eMode;
    int iVar7;
    int iVar8;
    int iVar9;
    u32 uCH[3];
    u32 uGain[3];
    u32 uShutter[3];
    char stShutter[3][10];
    char stGain[3][10];
    IspMidWorkParam_t tIspMidWorkParam;

    uCH[0] = 0;
    uCH[1] = 0;
    uCH[2] = 0;
    uGain[0] = 0;
    uGain[1] = 0;
    uGain[2] = 0;
    uShutter[0] = 0;
    uShutter[1] = 0;
    uShutter[2] = 0;
    if ((pIspChData == NULL) || (pIspChData->_bIspChnEn == 0))
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1f) < 0)
            CamOsPrintf("\0013%s channel %u not exist\n","LIBCAMERA_IspWqAddSensorShutterGain",nVifCh);
        IVar4 = ISPMID_WORK_FAIL;
    }
    else
    {
        eMode = pIspChData->_eIspRunMode;
        bVar1 = LIBCAMERA_IspMidIsFrameMode(eMode);
        MVar2 = COMMON_ISP_IsEnableHdrPipe(eMode);
        uShutter[0] = pIspChData->tAe.tAeOutput.Shutter;
        uGain[0] = pIspChData->tAe.tAeOutput.SensorGain;
        uCH[0] = nVifCh;
        if (MVar2 == 0)
        {
            CamOsMemcpy(stShutter,"Shutter",8);
            iVar9 = 1;
            CamOsMemcpy(stGain,"Gain",5);
        }
        else
        {
            uCH[1] = nVifCh + 1;
            iVar9 = 2;
            uGain[1] = uGain[0];
            uGain[0] = pIspChData->tAe.tAeOutput.SensorGainHDR;
            uShutter[1] = uShutter[0];
            uShutter[0] = pIspChData->tAe.tAeOutput.ShutterHDR;
            CamOsMemcpy(stShutter,"ShutterS",9);
            CamOsMemcpy(stGain,"GainS",6);
            CamOsMemcpy(stShutter + 1,"ShutterL",9);
            CamOsMemcpy(stGain + 1,"GainL",6);
        }
        IVar4 = ISPMID_WORK_OK;
        iVar7 = 0;
        do
        {
            tIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
            tIspMidWorkParam.SensorParam_t.uCH = uCH[iVar7];
            tIspMidWorkParam.SensorParam_t.uGain = uGain[iVar7];
            tIspMidWorkParam.SensorParam_t.uShutter = uShutter[iVar7];
            iVar8 = iVar7 + 1;
            IVar5 = IspMidWorkAdd(&pIspChData->_stIspIqWQ,uFrameID + u32Shutter_Frm_Cnt_Diff, LIBCAMERA_IspWqApplySensorShutter,ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam,stShutter[iVar7], (u32)bVar1 | u32Shutter_Frm_Cnt_Diff << 0x10);
            IVar6 = IspMidWorkAdd(&pIspChData->_stIspIqWQ,uFrameID + u32Gain_Frm_Cnt_Diff, LIBCAMERA_IspWqApplySensorGain,ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam,stGain[iVar7], (u32)bVar1 | u32Gain_Frm_Cnt_Diff << 0x10);
            IVar4 = IVar4 | IVar5 | IVar6;
            iVar7 = iVar8;
        } while (iVar9 != iVar8);
        IVar4 = -(u32)(IVar4 != ISPMID_WORK_OK);
    }
    return IVar4;
}

void LIBCAMERA_IspWqAddAeOutputParam(u32 nChSerialNum, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff)
{
    u8 bVar1;
    u32 uVar2;
    int v1;
    IspMidWorkParam_t tIspMidWorkParam;

    if (nChSerialNum < 4)
    {
        if ((pIspChData != NULL) && (pIspChData->_bIspChnEn != 0))
        {
            bVar1 = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
            tIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
            tIspMidWorkParam.SensorParam_t.uGain = pIspChData->tAe.tAeOutput.Shutter;
            tIspMidWorkParam.SensorParam_t.uShutter = pIspChData->tAe.tAeOutput.SensorGain;
            tIspMidWorkParam.RdmaParam_t.uBufSize = pIspChData->tAe.tAeOutput.IspGain;
            tIspMidWorkParam.AeOutputParam_t.ShutterHDR = pIspChData->tAe.tAeOutput.ShutterHDR;
            tIspMidWorkParam.AeOutputParam_t.SensorGainHDR = pIspChData->tAe.tAeOutput.SensorGainHDR;
            tIspMidWorkParam.AeOutputParam_t.IspGainHDR = pIspChData->tAe.tAeOutput.IspGainHDR;
            tIspMidWorkParam.AeOutputParam_t.HdrRatio = pIspChData->tAe.tAeOutput.HdrRatio;
            tIspMidWorkParam.AeOutputParam_t.HdrRatio1 = pIspChData->tAe.tAeOutput.HdrRatio1;
            tIspMidWorkParam.AeOutputParam_t.CurYx10 = pIspChData->tAe.tAeOutput.CurYx10;
            tIspMidWorkParam.AeOutputParam_t.AvgYx10 = pIspChData->tAe.tAeOutput.AvgYx10;
            tIspMidWorkParam.AeOutputParam_t.FNx10 = pIspChData->tAe.tAeOutput.FNx10;
            tIspMidWorkParam.AeOutputParam_t.DebandFPS = pIspChData->tAe.tAeOutput.DebandFPS;
            tIspMidWorkParam.SensorParam_t.uCH = nChSerialNum;
            IspMidWorkAdd(&pIspChData->_stIspIqWQ,uFrameID + u32IspAeOutputParamFrameDiff, LIBCAMERA_IspWqApplyAeOutputParam,ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, &tIspMidWorkParam,"AeOutParam", (u32)bVar1 | u32IspAeOutputParamFrameDiff << 0x10);
            goto LAB_60029bbe;
        }
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            goto LAB_60029bbe;
        v1 = 0xbbe;
    }
    else
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            goto LAB_60029bbe;
        v1 = 3000;
    }
    CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_IspWqAddAeOutputParam",v1);
    LAB_60029bbe:;
}

void LIBCAMERA_IspWqApplyIqShadow(void *pParam, u32 nIqGroup)
{
    if ((g_stCommonIspDev[*(int *)pParam]._pIspChDatas[*(u32 *)((int)pParam + 4)] != NULL) && (g_stCommonIspDev[*(int *)pParam]._pIspChDatas[*(u32 *)((int)pParam + 4)]->_bIspChnEn != 0))
        LIBCAMERA_CameraIspApplyIq(g_stCommonIspDev + *(int *)pParam,*(u32 *)((int)pParam + 4), *(u32 *)((int)pParam + 0x10),*(u32 *)((int)pParam + 8),*(u32 *)((int)pParam + 0xc));
}

void LIBCAMERA_IspWqApplySensorShutter(void *pParam, u32 nIqGroup)
{
    if (!(g_nIspDbgSkipFuncFlag & 1))
    {
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetUs(*(MI_U32 *)((int)pParam + 4), *(MI_U32 *)((int)pParam + 12));
        return;
    }
}

void LIBCAMERA_IspWqApplySensorGain(void *pParam, u32 nIqGroup)
{
    if (!(g_nIspDbgSkipFuncFlag & 1))
    {
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetGain(*(MI_U32 *)((int)pParam + 4), *(MI_U32 *)((int)pParam + 8));
        return;
    }
}

void LIBCAMERA_IspWqApplyAeOutputParam(void *pParam, u32 nIqGroup)
{
    u32 uVar1;
    int v1;
    CommonIspChData_t *pCVar2;

    if (*(u32 *)((int)pParam + 4) < 4)
    {
        pCVar2 = g_stCommonIspDev[*(int *)pParam]._pIspChDatas[*(u32 *)((int)pParam + 4)];
        if ((pCVar2 == NULL) || (pCVar2->_bIspChnEn == 0))
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                v1 = 0xb8a;
                goto LAB_60028300;
            }
        }
        else
        {
            pCVar2->tAe.tAeOutput.Shutter = *(MS_U32 *)((int)pParam + 8);
            pCVar2->tAe.tAeOutput.SensorGain = *(MS_U32 *)((int)pParam + 0xc);
            pCVar2->tAe.tAeOutput.IspGain = *(MS_U32 *)((int)pParam + 0x10);
            pCVar2->tAe.tAeOutput.ShutterHDR = *(MS_U32 *)((int)pParam + 0x14);
            pCVar2->tAe.tAeOutput.SensorGainHDR = *(MS_U32 *)((int)pParam + 0x18);
            pCVar2->tAe.tAeOutput.IspGainHDR = *(MS_U32 *)((int)pParam + 0x1c);
            pCVar2->tAe.tAeOutput.HdrRatio = *(MS_U32 *)((int)pParam + 0x30);
            pCVar2->tAe.tAeOutput.HdrRatio1 = *(MS_U32 *)((int)pParam + 0x34);
            pCVar2->tAe.tAeOutput.CurYx10 = *(MS_U32 *)((int)pParam + 0x20);
            pCVar2->tAe.tAeOutput.AvgYx10 = *(MS_U32 *)((int)pParam + 0x24);
            pCVar2->tAe.tAeOutput.FNx10 = *(MS_U16 *)((int)pParam + 0x28);
            pCVar2->tAe.tAeOutput.DebandFPS = *(MS_U32 *)((int)pParam + 0x2c);
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            v1 = 0xb83;
        LAB_60028300:
            CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_IspWqApplyAeOutputParam",v1);
            return;
        }
    }
}

void LIBCAMERA_IspSensorAeNotify(u32 nVifCh, CommonIspChData_t *pIspChData, SensorNotifyType_e eNofityFrameType)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    u32 uCh[3];

    uCh[1] = 0;
    if ((pIspChData == NULL) || (pIspChData->_bIspChnEn == 0))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
        {
            CamOsPrintf("\0013%s channel %u not exist\n","LIBCAMERA_IspSensorAeNotify",nVifCh);
            return;
        }
    }
    else if (-1 < (int)(g_nIspDbgSkipFuncFlag << 0x1f))
    {
        MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
        if ((MVar1 == 0) || ((nVifCh & 3) != 0))
        {
            iVar3 = 1;
        }
        else
        {
            iVar3 = 2;
            uCh[1] = nVifCh + 1;
        }
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify(nVifCh,eNofityFrameType);
        if (iVar3 == 2)
        {
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify(uCh[1],eNofityFrameType);
            return;
        }
    }
}

int LIBCAMERA_CameraIspRawFetchGetPathByNode(CameraRawFetchNode_e eNode, u32 *pnRawFetchCh, EXTRDMA_PATH *peExtRdmaPath)
{
    switch (eNode)
    {
        case eRawFetchNode_P0HEAD:
            *pnRawFetchCh = 0;
            *peExtRdmaPath = ISP_RDMA_SEG_DISABLE;
            break;
        case eRawFetchNode_P1HEAD:
            *pnRawFetchCh = 1;
            *peExtRdmaPath = ISP_RDMA_SEG_DISABLE;
            break;
        case eRawFetchNode_SEG0:
            *pnRawFetchCh = 0;
            *peExtRdmaPath = ISP_RDMA_SEG0;
            break;
        case eRawFetchNode_SEG2:
            *pnRawFetchCh = 0;
            *peExtRdmaPath = ISP_RDMA_SEG2;
            break;
        case eRawFetchNode_SEG3:
            *pnRawFetchCh = 0;
            *peExtRdmaPath = ISP_RDMA_SEG3;
            break;
        case eRawFetchNode_SEG4:
            *pnRawFetchCh = 0;
            *peExtRdmaPath = ISP_RDMA_SEG4;
            break;
        default:
            return -1;
    }

    return 0;
}

int LIBCAMERA_CameraIspRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    u32 uVar1;
    char *pcVar2;
    int iVar3;
    u32 uVar4;
    CommonIspChData_t *pCVar5;

    if ((nDevId != 0) || (3 < nSerialCh))
    {
        uVar1 = IspLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
            return -1;
        uVar4 = 0xd50;
        pcVar2 = "[%s, #%d] error!\n";
    LAB_6002a00a:
        CamOsPrintf(pcVar2,"LIBCAMERA_CameraIspRawFetch",uVar4);
        return -1;
    }
    pCVar5 = g_stCommonIspDev[0]._pIspChDatas[nSerialCh];
    if ((pCVar5 == NULL) || (pCVar5->_bIspChnEn == 0))
    {
        uVar1 = IspLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
            return -1;
        uVar4 = 0xd58;
        pcVar2 = "[%s, #%d] NULL!\n";
        goto LAB_6002a00a;
    }
    if (-1 < (short)ptRawFetchCfg->u16CapHdrRawEnable)
        goto LAB_6002a096;
    switch (pCVar5->_stIspCfgAttr.eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
            ptRawFetchCfg->ePixelFmt = eCameraPixelFmtDomain_Bayer8BPP;
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1c) < 0)
            {
                pcVar2 = "\0014HDR 8-bits\n";
            LAB_6002a06e:
                CamOsPrintf(pcVar2);
            }
            break;
        case ISP_DATAPRECISION_10:
            ptRawFetchCfg->ePixelFmt = eCameraPixelFmtDomain_Bayer10BPP;
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1c) < 0)
            {
                pcVar2 = "\0014HDR 10-bits\n";
                goto LAB_6002a06e;
            }
            break;
        case ISP_DATAPRECISION_12:
            ptRawFetchCfg->ePixelFmt = eCameraPixelFmtDomain_Bayer12BPP;
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1c) < 0)
            {
                pcVar2 = "\0014HDR 12-bits\n";
                goto LAB_6002a06e;
            }
            break;
        default:
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
                CamOsPrintf("[%s] data precision error!! fmt: %d\n","LIBCAMERA_CameraIspRawFetch", pCVar5->_stIspCfgAttr.eIspDataPrecision);
            break;
        case ISP_DATAPRECISION_16:
            ptRawFetchCfg->ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1c) < 0)
            {
                pcVar2 = "\0014HDR 16-bits\n";
                goto LAB_6002a06e;
            }
            break;
        case ISP_DATAPRECISION_FBC_12:
            ptRawFetchCfg->ePixelFmt = eCameraPixelFmtDomain_BayerFbc12;
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1c) < 0)
            {
                pcVar2 = "\0014HDR FBC12\n";
                goto LAB_6002a06e;
            }
    }
    ptRawFetchCfg->eBayerID = pCVar5->_stIspCfgAttr.eSnrBayerID;
    ptRawFetchCfg->nWidth = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nWidth;
    ptRawFetchCfg->nHeight = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nHeight;
    ptRawFetchCfg->nPitch = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nPitch;
    ptRawFetchCfg->nStartX = 0;
    uVar4 = *(u32 *)((char *)&g_stCommonIspDev[0].stIspHdrBufPoolInfo.nMiuAddr + 4);
    *(u32 *)&ptRawFetchCfg->nPhysAddr = (u32)g_stCommonIspDev[0].stIspHdrBufPoolInfo.nMiuAddr;
    *(u32 *)((int)&ptRawFetchCfg->nPhysAddr + 4) = uVar4;
    ptRawFetchCfg->eHdrType = pCVar5->stHdrCfg.eHDRMode;
LAB_6002a096:
    iVar3 = LIBCAMERA_CameraIspRawFetchConfig(0,eRawFetchNode,ptRawFetchCfg);
    return iVar3;
}

int LIBCAMERA_CameraIspRawFetchTrigger(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode)
{
    DRV_ISP_HANDLE handle;
    u32 uVar1;
    int iVar2;
    char *p0;
    u32 uVar3;
    u32 nRawFetchCh;
    EXTRDMA_PATH eExtRdmaPath;

    handle = DRV_ISP_GetHandle(nDevId);
    nRawFetchCh = 0;
    eExtRdmaPath = ISP_RDMA_SEG_DISABLE;
    if ((nDevId == 0) && (nSerialCh < 4))
    {
        if ((g_stCommonIspDev[0]._pIspChDatas[nSerialCh] == NULL) || (g_stCommonIspDev[0]._pIspChDatas[nSerialCh]->_bIspChnEn == 0))
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                uVar3 = 0xd9c;
                p0 = "[%s, #%d] NULL!\n";
                goto LAB_6002a16c;
            }
        }
        else if ((handle != (DRV_ISP_HANDLE)0x0) && (iVar2 = LIBCAMERA_CameraIspRawFetchGetPathByNode (eRawFetchNode,&nRawFetchCh,&eExtRdmaPath), iVar2 != -1))
        {
            iVar2 = DRV_ISP_DMA_RawFetchPipeTrigger(handle,nRawFetchCh);
            goto LAB_6002a156;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            uVar3 = 0xd94;
            p0 = "[%s, #%d] error!\n";
        LAB_6002a16c:
            CamOsPrintf(p0,"LIBCAMERA_CameraIspRawFetchTrigger",uVar3);
        }
    }
    iVar2 = -1;
LAB_6002a156:
    return iVar2;
}

int LIBCAMERA_CameraIspImageStoreGetCounter(u32 nDevId, u32 u32Channel, u32 *pu32IspImageStoreCounter)
{
    u32 uVar1;
    int v1;
    CommonIspChData_t *pCVar2;

    if (u32Channel < 4)
    {
        pCVar2 = g_stCommonIspDev[nDevId]._pIspChDatas[u32Channel];
        if ((pCVar2 != NULL) && (pCVar2->_bIspChnEn != 0))
        {
            *pu32IspImageStoreCounter = pCVar2->nIspImageStoreCounter & 0x7fffffff;
            return 0;
        }
        uVar1 = IspLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
            return -1;
        v1 = 0x1025;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
            return -1;
        v1 = 0x101d;
    }
    CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_CameraIspImageStoreGetCounter",v1);
    return -1;
}

void LIBCAMERA_CameraIspImageStoreLineCntHitProc(void *pData, void *pParam)
{
    u32 uVar1;
    u32 uVar2;
    CommonIspChData_t *pIspChData = pData;

    CamOsMutexLock(&g_stCommonIspDev[pIspChData->_uIspDevId].stIspMutexLock);
    if ((pIspChData == NULL) || (pIspChData->_bIspChnEn == 0))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_CameraIspImageStoreLineCntHitProc",0x1039);
        uVar2 = pIspChData->_uIspDevId;
    }
    else
    {
        pIspChData->nIspImageStoreCounter = pIspChData->nIspImageStoreCounter + 1;
        uVar2 = pIspChData->_uIspDevId;
    }
    CamOsMutexUnlock(&g_stCommonIspDev[uVar2].stIspMutexLock);
}

void LIBCAMERA_CameraIspCaptureRawWdmaDoneProc(void *pData, void *pParam)
{
    u32 uVar1;
    DrvIspHandle_t *handle;
    u32 nDevId;
    CommonIspChData_t *pIspChData = pData;

    if ((pIspChData != NULL) && (pIspChData->_bIspChnEn != 0))
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        nDevId = pIspChData->_uIspDevId;
        handle = DRV_ISP_GetHandle(nDevId);
        if (pIspChData->nIspImageStoreCounter != 0)
        {
            COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId,NULL,E_ISP_CMDQ_IF_CB_RIU);
            DRV_ISP_DMA_RawStorePipeDisable(handle,0);
            DRV_ISP_RegisterCallback(handle,E_ISP_CB_TYPE_ISP_WDMA0_DONE,(DrvIspCallback)0x0,NULL);
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
                CamOsPrintf("[%s] Pipe0 DONE\n","LIBCAMERA_CameraIspCaptureRawWdmaDoneProc");
        }
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("[R]\n");
        pIspChData->nIspImageStoreCounter = pIspChData->nIspImageStoreCounter + 1;
        CamOsMutexUnlock(&g_stCommonIspDev[nDevId].stIspMutexLock);
        return;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1e) < 0)
    {
        CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_CameraIspCaptureRawWdmaDoneProc",0x125f);
        return;
    }
}

int LIBCAMERA_CameraIspCapture3aStatistic(u32 nDevId, u32 nCh, u32 u32BufType, void *pVirAddr)
{
    u32 uVar1;
    u32 uVar2;
    void *pvVar3;
    CommonIspChData_t *pCVar4;

    pCVar4 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (pCVar4 == NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, nDevId = %d, data:NULL\n","LIBCAMERA_CameraIspCapture3aStatistic",nDevId);
        return -1;
    }
    switch (u32BufType)
    {
        case 0:
            pvVar3 = pCVar4->_pstIspAllStatsRefBuf.pAE0;
            if ((pvVar3 != NULL) && (pVirAddr != NULL))
                CamOsMemcpy(pVirAddr,pvVar3,0x1000);
            uVar1 = 0x1000;
            goto LAB_6002b31c;
        case 1:
            pvVar3 = pCVar4->_pstIspAllStatsRefBuf.pAWB;
            if ((pvVar3 != NULL) && (pVirAddr != NULL))
                CamOsMemcpy(pVirAddr,pvVar3,0x8700);
            uVar1 = 0x8700;
            goto LAB_6002b31c;
        case 2:
            pvVar3 = pCVar4->_pstIspAllStatsRefBuf.pHisto0;
            if ((pvVar3 != NULL) && (pVirAddr != NULL))
                CamOsMemcpy(pVirAddr,pvVar3,0x200);
            uVar1 = 0x200;
            goto LAB_6002b31c;
        case 3:
            uVar1 = pCVar4->stIsp3dnrRefBufPoolInfo.nBufSize;
            pvVar3 = pCVar4->stIsp3dnrRefBufPoolInfo.pVirt;
            break;
        case 4:
            uVar1 = pCVar4->stIsp3dnrHistBufPoolInfo.nBufSize;
            pvVar3 = pCVar4->stIsp3dnrHistBufPoolInfo.pVirt;
            break;
        case 5:
            pvVar3 = pCVar4->stIsp3dnrMotBufPoolInfo.pVirt;
            uVar1 = pCVar4->stIsp3dnrMotBufPoolInfo.nBufSize >> 1;
            break;
        case 6:
            uVar1 = pCVar4->stIspWdrBufPoolInfo.nBufSize;
            pvVar3 = pCVar4->stIspWdrBufPoolInfo.pVirt;
            break;
        case 7:
            uVar1 = pCVar4->stIspWdrSmaBufPoolInfo.nBufSize;
            pvVar3 = pCVar4->stIspWdrSmaBufPoolInfo.pVirt;
            break;
        default:
            uVar2 = IspLogGetEn();
            uVar1 = 0;
            if ((uVar2 & 1) != 0)
            {
                uVar1 = 0;
                CamOsPrintf("LIBCAMERA_CameraIspCapture3aStatistic: Invalid type!!!!\n");
            }
            goto LAB_6002b31c;
    }
    if ((pvVar3 != NULL) && (pVirAddr != NULL))
        CamOsMemcpy(pVirAddr,pvVar3,uVar1);
LAB_6002b31c:
    uVar2 = IspLogGetEn();
    if ((uVar2 & 1) != 0)
        CamOsPrintf("[%d][%d]LIBCAMERA_CameraIspCapture3aStatistic: type=%d , BufAddr=%p, nCopySize = %d\n" ,nDevId,nCh,u32BufType,pVirAddr,uVar1);
    return 0;
}

int LIBCAMERA_CameraIspGetAeStats(u32 nDevId, int nCh, int nAeWinSel, uint nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY)
{
    u16 u16U2BlkNumY;
    u32 u32Val;
    u32 num;
    void *src;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((((nCh < 4) && (pIspChDatas != NULL)) && (pAvgs != NULL)) &&
        ((pBlkX != NULL && (pBlkY != NULL))))
    {
        u32Val = (u32)pIspChDatas->_stIspCfgAttr.tAeWin.u2BlkNum_x;
        u16U2BlkNumY = pIspChDatas->_stIspCfgAttr.tAeWin.u2BlkNum_y;
        *pBlkX = u32Val;
        *pBlkY = (u32)pIspChDatas->_stIspCfgAttr.tAeWin.u2BlkNum_y;
        num = u32Val * u16U2BlkNumY * 4;
        if (nBufSize <= num)
        {
            num = nBufSize;
        }
        if (pIspChDatas->_bIspChnEn == 0)
        {
            u32Val = IspLogGetEn();
            num = 0;
            if ((u32Val & 1) != 0)
            {
                CamOsPrintf("%s, NG\n", __FUNCTION__);
                num = 0;
            }
        }
        else
        {
            if (!nAeWinSel)
            {
                src = pIspChDatas->_pstIspAllStatsRefBuf.pAE0;
            }
            else
            {
                if (nAeWinSel != 1)
                {
                    return 0;
                }
                src = pIspChDatas->_pstIspAllStatsRefBuf.pAE1;
            }
            if (!src)
            {
                num = 0;
            }
            else
            {
                CamOsMemcpy(pAvgs, src, num);
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        num = -1;
    }
    return num;
}

int LIBCAMERA_CameraIspGetAwbStats(u32 nDevId, int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY)
{
    u16 uVar1;
    u32 uVar2;
    u32 uVar3;
    void *p1;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((((nCh < 4) && (v3 != NULL)) && (pAvgs != NULL)) && ((pBlkX != NULL && (pBlkY != NULL))))
    {
        uVar3 = (u32)v3->_stIspCfgAttr.tAwbWin.u2BlkNum_x;
        uVar1 = v3->_stIspCfgAttr.tAwbWin.u2BlkNum_y;
        *pBlkX = uVar3;
        *pBlkY = (u32)v3->_stIspCfgAttr.tAwbWin.u2BlkNum_y;
        uVar2 = 0;
        if (v3->_bIspChnEn != 0)
        {
            uVar2 = uVar1 * uVar3 * 3;
            if (nBufSize <= uVar2)
                uVar2 = nBufSize;
            if (nAwbSrcSel == 1)
            {
                p1 = v3->_pstIspAllStatsRefBuf.pAWB_short_frame;
            }
            else
                p1 = v3->_pstIspAllStatsRefBuf.pAWB;
            if (p1 != NULL)
                CamOsMemcpy(pAvgs,p1,uVar2);
        }
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetAwbStats",nDevId,nCh,v3);
        uVar2 = 0xffffffff;
    }
    return uVar2;
}

int LIBCAMERA_CameraIspGetHistoStats(u32 nDevId, int nCh, int nHistoSel, unsigned int nBufSize, u16 *pHisto)
{
    MS_BOOL MVar1;
    u32 uVar2;
    void *p1;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((3 < nCh) || (v3 == NULL)) || (pHisto == NULL))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetHistoStats",nDevId,nCh,v3);
        return -1;
    }
    if (v3->_bIspChnEn == 0)
        return 0;
    if (0xff < nBufSize)
        nBufSize = 0x100;
    if (nHistoSel == 1)
    {
        if (v3->_pstIspAllStatsRefBuf.pHisto1 == NULL)
            return 0;
        p1 = (void *)((int)v3->_pstIspAllStatsRefBuf.pHisto0 + nBufSize);
    }
    else if (nHistoSel == 2)
    {
        if (v3->_pstIspAllStatsRefBuf.pHisto0_Short_Frame == NULL)
            return 0;
        MVar1 = COMMON_ISP_IsEnableHdrPipe(v3->_eIspRunMode);
        if (MVar1 == 0)
        {
            CamOsMemset(pHisto,0,nBufSize);
            return nBufSize;
        }
        p1 = v3->_pstIspAllStatsRefBuf.pHisto0_Short_Frame;
    }
    else if ((nHistoSel != 0) || (p1 = v3->_pstIspAllStatsRefBuf.pHisto0, p1 == NULL))
        return 0;
    CamOsMemcpy(pHisto,p1,nBufSize);
    return nBufSize;
}

int LIBCAMERA_CameraIspGetAfStats(u32 nDevId, int nCh, uint nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num)
{
    void *pAF2;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pIspChDatas != NULL)) &&
        (pAvgs != NULL))
    {
        if (pIspChDatas->_bIspChnEn == 0 || row_num > 15)
        {
            nBufSize = 0;
        }
        else
        {
            pAF2 = pIspChDatas->_pstIspAllStatsRefBuf.pAF;
            if (!pAF2)
            {
                nBufSize = 0;
            }
            else
            {
                if (nBufSize > 0x1bf)
                {
                    nBufSize = 0x1c0;
                }
                CamOsMemcpy(pAvgs, (void *)(nBufSize * row_num + (int)pAF2), nBufSize);
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        nBufSize = -1;
    }
    return nBufSize;
}

int LIBCAMERA_CameraIspGetRgbIrHistoStats(u32 nDevId, int nCh, uint nBufSize, u16 *pHisto)
{
    void *src;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pIspChDatas != NULL)) && (pHisto != NULL))
    {
        if (pIspChDatas->_bIspChnEn == 0 || pIspChDatas->_stIspCfgAttr.eSnrRgbIrId == RGBIR_NONE)
        {
            nBufSize = 0;
        }
        else
        {
            src = pIspChDatas->_pstIspAllStatsRefBuf.pRGBIR;
            if (!src)
            {
                nBufSize = 0;
            }
            else
            {
                if (nBufSize > 0x1ff)
                {
                    nBufSize = 0x200;
                }
                CamOsMemcpy(pHisto, src, nBufSize);
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        nBufSize = -1;
    }
    return nBufSize;
}

int LIBCAMERA_CameraIspGetVipHistoStats(u32 nDevId, int nCh, uint nBufSize, u16 *pHisto)
{
    void *src;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pIspChDatas != NULL)) && (pHisto != NULL))
    {
        if (pIspChDatas->_bIspChnEn == 0)
        {
            nBufSize = 0;
        }
        else
        {
            src = pIspChDatas->_pstIspAllStatsRefBuf.pHistoVip;
            if (!src)
            {
                nBufSize = 0;
            }
            else
            {
                if (nBufSize > 0x1ff)
                {
                    nBufSize = 0x200;
                }
                CamOsMemcpy(pHisto, src, nBufSize);
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        nBufSize = -1;
    }
    return nBufSize;
}

int LIBCAMERA_CameraIspSetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data)
{
    CommonIspChData_t *pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    DRV_ISP_HANDLE stHandle = DRV_ISP_GetHandle(nDevId);

    if (nCh >= 4 || !pROI_data || !pIspChData || !stHandle)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChData);
        return -1;
    }
    if (!(COMMON_ISP_GetBypassCus3A(nDevId, nCh) & 0x20))
    {
        pIspChData->_stIspCfgAttr.tAfWin.u16AfRoiMode        = pROI_data->mode;
        pIspChData->_stIspCfgAttr.tAfWin.u16VerticalBlockNum = pROI_data->u32_vertical_block_number;
        pIspChData->_bIsRunStateExecIspPipe                  = 1;
    }
    return 0;
}

int LIBCAMERA_CameraIspGetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pROI_data != NULL)) &&
        (pIspChDatas != NULL))
    {
        s32Val = 0;
        pROI_data->mode = (u32)pIspChDatas->_stIspCfgAttr.tAfWin.u16AfRoiMode;
        pROI_data->u32_vertical_block_number = (u32)pIspChDatas->_stIspCfgAttr.tAfWin.u16VerticalBlockNum;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfBNR(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    char *szFmt;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    const void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (data != NULL)) && (pVal != NULL)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if (!(stMSU32 & 0x20))
        {
            if (pVal->_stIspCfgAttr.u8AfSource != 0)
            {
                if (IspLogGetEn() & 2)
                {
                    pVal = (CommonIspChData_t *)(u32)pVal->_stIspCfgAttr.u8AfSource;
                    szFmt = "[%s] Fail, nDevId = %u, nCh = %u, AFSource:%u not support\n";
                    goto next;
                }
                goto next2;
            }
            CamOsMemcpy(&pVal->_stIspCfgAttr.tAfBNR, data, 2);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        if (IspLogGetEn() & 2)
        {
            szFmt = "[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n";
        next:
            CamOsPrintf(szFmt, __FUNCTION__, nDevId, nCh, pVal, s32Val, pVal2);
        }
    next2:
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfBNR(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL))
    {
        CamOsMemcpy(data, &pIspChDatas->_stIspCfgAttr.tAfBNR, 2);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pdata != NULL)) && (pIspChDatas != NULL)) && (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x20) == 0)
        {
            CamOsMemcpy(&pIspChDatas->_stIspCfgAttr.tAfYParam, pdata, 3);
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pdata != NULL)) && (pIspChDatas != NULL))
    {
        CamOsMemcpy(pdata, &pIspChDatas->_stIspCfgAttr.tAfYParam, 3);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pdata != NULL)) &&
         (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        s32Val = 0;
        pIspChDatas->_stIspCfgAttr.u8AfSource = (u8)*pdata;
        pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pdata != NULL)) && (pIspChDatas != NULL))
    {
        s32Val = 0;
        *pdata = (u32)pIspChDatas->_stIspCfgAttr.u8AfSource;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata)
{
    DRV_ISP_HANDLE pvVar1;
    u32 uVar2;
    int iVar3;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    pvVar1 = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pdata != NULL)) && (v3 != NULL)) && (pvVar1 != (DRV_ISP_HANDLE)0x0))
    {
        v3->_stIspCfgAttr.aeSource.select = *pdata;
        if (v3->_bIspChnEn == 0)
            v3->_stIspCfgAttr.aeSource.dirty = 1;
        CamOsMemset(&v3->_stIspCfgAttr.tAeWinCropMax,0,0x10);
        iVar3 = 0;
        v3->_bIsRunStateExecIspPipe = 1;
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspSetAeSource",nDevId,nCh,v3);
        iVar3 = -1;
    }
    return iVar3;
}

int LIBCAMERA_CameraIspGetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata)
{
    u32 uVar1;
    int iVar2;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pdata != NULL)) && (v3 != NULL))
    {
        iVar2 = 0;
        *pdata = v3->_stIspCfgAttr.aeSource.select;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetAeSource",nDevId,nCh,v3);
        iVar2 = -1;
    }
    return iVar2;
}

int LIBCAMERA_CameraIspSetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata)
{
    MS_BOOL MVar1;
    DRV_ISP_HANDLE pvVar2;
    u32 uVar3;
    int iVar4;
    ISP_AWB_SOURCE_SELECT_e IVar5;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    pvVar2 = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pdata != NULL)) && (v3 != NULL)) && (pvVar2 != (DRV_ISP_HANDLE)0x0))
    {
        MVar1 = COMMON_ISP_IsEnableHdrPipe(v3->_eIspRunMode);
        IVar5 = pdata->eAwbSrcSE;
        if (MVar1 == 0)
        {
            v3->_stIspCfgAttr.awbSource.select = IVar5;
            v3->_eIspAwbSrcSel = IVar5 & 0x7f;
            v3->_bIsRunStateExecIspPipe = 1;
        }
        else
        {
            v3->_eIspAwbSrcSelDefSe = IVar5;
            IVar5 = pdata->eAwbSrcLE;
            v3->_eIspAwbSrcSelDefLe = IVar5;
            v3->_stIspCfgAttr.awbSource.select = IVar5;
            v3->_eIspAwbSrcSel = IVar5 & 0x7f;
        }
        if (v3->_bIspChnEn == 0)
        {
            v3->_stIspCfgAttr.awbSource.dirty = 1;
            iVar4 = 0;
        }
        else
            iVar4 = 0;
    }
    else
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspSetAwbSource",nDevId,nCh,v3);
        iVar4 = -1;
    }
    return iVar4;
}

int LIBCAMERA_CameraIspGetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    ISP_AWB_SOURCE_SELECT_e IVar4;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pdata != NULL)) && (v3 != NULL))
    {
        MVar1 = COMMON_ISP_IsEnableHdrPipe(v3->_eIspRunMode);
        if (MVar1 == 0)
        {
            IVar4 = v3->_eIspAwbSrcSel;
            pdata->eAwbSrcSE = IVar4;
            pdata->eAwbSrcLE = IVar4;
            iVar3 = 0;
        }
        else
        {
            iVar3 = 0;
            pdata->eAwbSrcSE = v3->_eIspAwbSrcSelDefSe;
            pdata->eAwbSrcLE = v3->_eIspAwbSrcSelDefLe;
        }
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetAwbSource",nDevId,nCh,v3);
        iVar3 = -1;
    }
    return iVar3;
}

int LIBCAMERA_CameraIspSetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;
    MS_CAM_AF_WIN *src;
    IspAfSubWin_t *dest;
    IspAfSubWin_t *pVal2;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pdata != NULL)) &&
         (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if (!(u32BypassCus3A & 0x20))
        {
            src = pdata->stParaAPI;
            dest = pIspChDatas->_stIspCfgAttr.tAfWin.AfSubWin;
            do
            {
                pVal2 = dest + 1;
                CamOsMemcpy(dest, src, 0x10);
                src++;
                pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
                dest = pVal2;
            } while ((IspAfFilterAttr_t *)pVal2 != &pIspChDatas->_stIspCfgAttr.tAfFilterAttr);
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata)
{
    MS_CAM_AF_WIN *pVal;
    int s32Val;
    IspAfSubWin_t *src;
    MS_CAM_AF_WIN *dest;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((((nCh < 4) && (pdata != NULL)) &&
         (pIspChDatas != NULL)) &&
        ((pIspChDatas->_stIspSnrInfo.nWidth != 0 && (pIspChDatas->_stIspSnrInfo.nHeight != 0))))
    {
        src = pIspChDatas->_stIspCfgAttr.tAfWin.AfSubWin;
        dest = pdata->stParaAPI;
        do
        {
            pVal = dest + 1;
            CamOsMemcpy(dest, src, 0x10);
            src++;
            dest = pVal;
        } while ((MS_CAM_AF_WINDOW_TYPE_t *)pVal != pdata + 1);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pAFFilterAttr != NULL)) &&
         (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x20) == 0)
        {
            CamOsMemcpy(&pIspChDatas->_stIspCfgAttr.tAfFilterAttr, pAFFilterAttr, 0x54);
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pAFFilterAttr != NULL)) &&
        (pIspChDatas != NULL))
    {
        CamOsMemcpy(pAFFilterAttr, &pIspChDatas->_stIspCfgAttr.tAfFilterAttr, 0x54);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfFilterSq(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x20) == 0)
        {
            CamOsMemcpy(&pIspChDatas->_stIspCfgAttr.tAfFilterSq, data, 0x5a);
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfFilterSq(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL))
    {
        CamOsMemcpy(data, &pIspChDatas->_stIspCfgAttr.tAfFilterSq, 0x5a);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfPreFilter(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x20) == 0)
        {
            CamOsMemcpy(&pIspChDatas->_stIspCfgAttr.tAfPreFilter, data, 12);
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfPreFilter(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL))
    {
        CamOsMemcpy(data, &pIspChDatas->_stIspCfgAttr.tAfPreFilter, 12);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfFirFilter(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x20) == 0)
        {
            CamOsMemcpy(&pIspChDatas->_stIspCfgAttr.tAfFirFilter, data, 3);
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfFirFilter(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL))
    {
        CamOsMemcpy(data, &pIspChDatas->_stIspCfgAttr.tAfFirFilter, 3);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfYMap(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x20) == 0)
        {
            CamOsMemcpy(&pIspChDatas->_stIspCfgAttr.tAfYMap, data, 0x1e);
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfYMap(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL))
    {
        CamOsMemcpy(data, &pIspChDatas->_stIspCfgAttr.tAfYMap, 0x1e);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfLdg(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x20) == 0)
        {
            CamOsMemcpy(&pIspChDatas->_stIspCfgAttr.tAfLdg, data, 0x28);
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfLdg(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL))
    {
        CamOsMemcpy(data, &pIspChDatas->_stIspCfgAttr.tAfLdg, 0x28);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfPeakMode(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x20) == 0)
        {
            CamOsMemcpy(&pIspChDatas->_stIspCfgAttr.tAfPeakMode, data, 4);
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfPeakMode(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (data != NULL)) && (pIspChDatas != NULL))
    {
        CamOsMemcpy(data, &pIspChDatas->_stIspCfgAttr.tAfPeakMode, 4);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfGMode(u32 nDevId, int nCh, void *data)
{
    CommonIspChData_t *pVal;

    pVal = (nCh < 4) ? g_stCommonIspDev[nDevId]._pIspChDatas[nCh] : NULL;
    if (!data || !pVal)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        return -1;
    }
    CamOsMemcpy(data, &pVal->_stIspCfgAttr.tAfGMode, sizeof(IspAfGMode_t));
    return 0;
}

int LIBCAMERA_CameraIspSetAfGMode(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    char *szFmt;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    const void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (data != NULL)) && (pVal != NULL)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            if (pVal->_stIspCfgAttr.u8AfSource == 0)
            {
                if (IspLogGetEn() & 2)
                {
                    pVal = (CommonIspChData_t *)(u32)pVal->_stIspCfgAttr.u8AfSource;
                    szFmt = "[%s] Fail, nDevId = %u, nCh = %u, AFSource:%u not support\n";
                    goto next;
                }
                goto next2;
            }
            CamOsMemcpy(&pVal->_stIspCfgAttr.tAfGMode, data, 1);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        if (IspLogGetEn() & 2)
        {
            szFmt = "[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n";
        next:
            CamOsPrintf(szFmt, __FUNCTION__, nDevId, nCh, pVal, s32Val, pVal2);
        }
    next2:
        s32Val = -1;
    }
    return s32Val;
}

u32 _IspGetDelayValidStatsFrame(CommonIspChData_t *pChData)
{
    MS_BOOL bRet;
    MS_BOOL bIsPreRotMode;
    u8 u8Val;
    u32 u32AEShutterDelay;
    u32 u32Val2;

    bRet = COMMON_ISP_SensorBindExist(pChData->_uIspSensorBindId);
    u32Val2 = 0;
    if (bRet)
    {
        u32Val2 = pChData->_stIspSnrInfo.nAEGainDelay;
        u32AEShutterDelay = pChData->_stIspSnrInfo.nAEShutterDelay;
        if (u32Val2 < u32AEShutterDelay)
        {
            u32Val2 = u32AEShutterDelay;
        }
    }
    u8Val = LIBCAMERA_IspMidIsFrameMode(pChData->_eIspRunMode);
    if (u8Val)
    {
        u32Val2 += 2;
    }
    bIsPreRotMode = HalIspIsPreRotMode(pChData->_eIspRotationType);
    if (bIsPreRotMode)
    {
        u32Val2++;
    }
    return u32Val2 + 1;
}

int LIBCAMERA_CameraIspGetAwbCurStatus(u32 nDevId, int nCh, CusAWBInfo_t *pStatus)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    CommonIspChData_t *v3;
    int iVar4;
    CommonIspChData_t **ppCVar5;
    int iVar6;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (v3 != NULL)) && (pStatus != NULL))
    {
        iVar3 = 0;
        if ((v3->_uIspCtrlFlag & 0x20) != 0)
        {
            pStatus->AvgBlkX = (u32)v3->_stIspCfgAttr.tAwbWin.u2BlkNum_x;
            pStatus->AvgBlkY = (u32)v3->_stIspCfgAttr.tAwbWin.u2BlkNum_y;
            pStatus->CurRGain = (u32)v3->tAwb.tAwbOutput.tGain.nRgain;
            pStatus->CurGGain = (u32)v3->tAwb.tAwbOutput.tGain.nGrgain;
            pStatus->CurBGain = (u32)v3->tAwb.tAwbOutput.tGain.nBgain;
            pStatus->i4BVx16384 = v3->tAe.tAeOutput.i4BVx16384;
            pStatus->WeightY = v3->tAe.tAeOutput.CurYx10;
            MVar1 = COMMON_ISP_IsEnableHdrPipe(v3->_eIspRunMode);
            pStatus->HDRMode = MVar1 != 0;
            MVar1 = COMMON_ISP_IsSync3aMode(v3->eSync3aGroupId);
            if (MVar1 == 0)
            {
                *(u8 *)&pStatus->nChSync3AType = 0;
                *(u8 *)((int)&pStatus->nChSync3AType + 1) = 0;
                *(u8 *)((int)&pStatus->nChSync3AType + 2) = 0;
                *(u8 *)((int)&pStatus->nChSync3AType + 3) = 0;
                pStatus->nGroupSyncChNum = 0;
                *(u8 *)&pStatus->nAwbStatsPostProcessing = 0;
                *(u8 *)((int)&pStatus->nAwbStatsPostProcessing + 1) = 0;
                *(u8 *)((int)&pStatus->nAwbStatsPostProcessing + 2) = 0;
                *(u8 *)((int)&pStatus->nAwbStatsPostProcessing + 3) = 0;
                iVar3 = 0;
            }
            else
            {
                iVar6 = 0;
                pStatus->nChSync3AType = v3->eSync3aType;
                pStatus->nAwbStatsPostProcessing = v3->eAwbStatsPostProcessing;
                iVar3 = 0;
                ppCVar5 = g_stCommonIspDev[0]._pIspChDatas;
                do
                {
                    MVar1 = COMMON_ISP_IsSameSync3aGroup(v3->eSync3aGroupId,*ppCVar5);
                    iVar4 = iVar3;
                    if (MVar1 != 0)
                    {
                        iVar4 = iVar3 + 1;
                        pStatus->stSync3AChMap[iVar3].nDevId = 0;
                        pStatus->stSync3AChMap[iVar3].nCh = (MI_U8)iVar6;
                    }
                    iVar6 = iVar6 + 1;
                    iVar3 = iVar4;
                    ppCVar5 = ppCVar5 + 1;
                } while (iVar6 != 4);
                iVar3 = 0;
                pStatus->nGroupSyncChNum = (MI_U8)iVar4;
            }
        }
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetAwbCurStatus",nDevId,nCh,v3);
        iVar3 = -1;
    }
    return iVar3;
}

int LIBCAMERA_CameraIspSetAwbParam(u32 nDevId, int nCh, CusAwbOutput_t *pParam)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    CommonIspChData_t *pIspChData;
    u32 uVar4;
    u32 uVar5;

    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((3 < nCh) || (pIspChData == NULL)) || (pParam == NULL))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspSetAwbParam",nDevId,nCh,pIspChData);
        return -1;
    }
    if (((int)(pIspChData->_uIspCtrlFlag << 0x1a) < 0) && (uVar2 = pIspChData->_uIspCus3aFlag, (int)(uVar2 << 0x1a) < 0))
    {
        if ((pIspChData->_bIspChnEn == 0) && (((pIspChData->tAwb.tAwbOutput.tGain.nRgain != 0x400 || (*(u16 *)((char *)&iVar3 + 0) = pIspChData->tAwb.tAwbOutput.tGain.nGrgain, *(u16 *)((char *)&iVar3 + 2) = pIspChData->tAwb.tAwbOutput.tGain.nGbgain, iVar3 != 0x4000400)) || (pIspChData->tAwb.tAwbOutput.tGain.nBgain != 0x400))))
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1f) < 0)
                CamOsPrintf("[%s]Skip R=%d, G=%d, B=%d\n","LIBCAMERA_CameraIspSetAwbParam",pParam->R_gain, pParam->G_gain,pParam->B_gain);
        }
        else
        {
            if (pParam->Change != 0)
            {
                pIspChData->tAwb.tAwbOutput.tGain.nRgain = (MS_U16)pParam->R_gain;
                pIspChData->tAwb.tAwbOutput.tGain.nGrgain = (MS_U16)pParam->G_gain;
                pIspChData->tAwb.tAwbOutput.tGain.nGbgain = (MS_U16)pParam->G_gain;
                pIspChData->tAwb.tAwbOutput.tGain.nBgain = (MS_U16)pParam->B_gain;
                pIspChData->tAwb.tAwbOutput.nColorTmp = (MS_U16)pParam->ColorTmp;
            }
            if (-1 < (int)(g_nIspDbgSkipFuncFlag << 0x1e))
            {
                if ((int)(uVar2 << 0x16) < 0)
                {
                    pIspChData->_uIspCus3aFlag = uVar2 & 0xfffffdff;
                    pIspChData->_stIspCfgAttr.earlyAwbDone.ratio = 100;
                    MVar1 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID) ;
                    if (MVar1 != 0)
                    {
                        if (*(int *)((int)&pIspChData->_u64IspFrameCount + 4) == 0 && (u32)pIspChData->_u64IspFrameCount < 3)
                        {
                            uVar4 = pIspChData->_uIspIqActIndex;
                            MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
                            pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = MVar1;
                            pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.wbg.r_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nRgain;
                            pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.wbg.gr_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGrgain;
                            pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.wbg.gb_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGbgain;
                            pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nBgain;
                            uVar5 = pIspChData->_uIspIqActIndex;
                            uVar2 = IspLogGetEn();
                            if ((int)(uVar2 << 0x1f) < 0)
                                CamOsPrintf("[EarlyAwb] Run early AWB R:%d G:%d B:%d\n", pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.wbg.r_gain, pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.wbg.gr_gain, pIspChData->tIq[uVar4].tIqOutput.tIsp.Shd.wbg.b_gain);
                            COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, g_stCommonIspDev[pIspChData->_uIspDevId]._pstIspLocalCmdqHnd, E_ISP_CMDQ_IF_CB_CMDQ);
                            DRV_ISP_ApplyAwbGain(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.wbg,10);
                            DRV_ISP_3aStatisticConfig(g_stDrvIspHnd + pIspChData->_uIspDevId,&pIspChData->_stIspCfgAttr);
                            COMMON_ISP_CmdqBuffKick(pIspChData->_uIspDevId);
                            return 0;
                        }
                        pIspChData->_bIsRunStateExecIspPipe = 1;
                        uVar2 = IspLogGetEn();
                        if (-1 < (int)(uVar2 << 0x1f))
                            return 0;
                        CamOsPrintf("[EarlyAwb] WARNING!! Run early AWB too late\n");
                        return 0;
                    }
                }
                if (pIspChData->_bIspChnEn != 0)
                    COMMON_ISP_ProcFrameIQ(pIspChData,E_ISP_STATE_SET_AWB);
            }
        }
    }
    return 0;
}

int LIBCAMERA_CameraIspSetAeWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY)
{
    DRV_ISP_HANDLE stHandle;
    MS_U32 stMSU32;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    stHandle = DRV_ISP_GetHandle(nDevId);
    if (((nCh < 4) && (pIspChDatas != NULL)) && (stHandle != (DRV_ISP_HANDLE)0))
    {
        if (nBlkNumX == 0x80 && nBlkNumY == 0x5a)
        {
            stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
            if ((stMSU32 & 8) == 0)
            {
                pIspChDatas->_stIspCfgAttr.tAeWin.u2BlkNum_x = 0x80;
                pIspChDatas->_stIspCfgAttr.tAeWin.u2BlkNum_y = 0x5a;
                pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
            }
            return 0;
        }
        ISPMID_ERR("[%s] error!AE block number must be 32x32. New is (%d, %d)\n", __FUNCTION__, nBlkNumX, nBlkNumY);
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
    }
    return -1;
}

int LIBCAMERA_CameraIspSetAeWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect)
{
    DRV_ISP_HANDLE stHandle;
    u32 u32InHeight;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;
    u32 u32InWidth;
    u8 u8Vals[20];

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    stHandle = DRV_ISP_GetHandle(nDevId);
    if (((!pIspChDatas) || (pIspChDatas->_bIspChnEn == 0)) ||
        (stHandle == (DRV_ISP_HANDLE)0))
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    else
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 8) == 0)
        {
            CamOsMemcpy(u8Vals, &pIspChDatas->_stIspCfgAttr.tAeWinCrop, 0x10);
            pIspChDatas->_stIspCfgAttr.tAeWin.u2BlkSize_x = 0;
            pIspChDatas->_stIspCfgAttr.tAeWin.u2BlkSize_y = 0;
            u32InWidth = (u32)pIspChDatas->_stIspCfgAttr.u16InWidth;
            u32InHeight = (u32)pIspChDatas->_stIspCfgAttr.u16InHeight;
            pIspChDatas->_stIspCfgAttr.tAeWinCrop.x = u32InWidth * pstRect->x >> 10;
            pIspChDatas->_stIspCfgAttr.tAeWinCrop.y = u32InHeight * pstRect->y >> 10;
            pIspChDatas->_stIspCfgAttr.tAeWinCrop.w = u32InWidth * pstRect->w >> 10;
            pIspChDatas->_stIspCfgAttr.tAeWinCrop.h = u32InHeight * pstRect->h >> 10;
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAwbWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if (((nCh < 4) && (pIspChDatas != NULL)) && (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x10) == 0)
        {
            if (!nBlkNumX)
            {
                nBlkNumX = 4;
            }
            pIspChDatas->_stIspCfgAttr.tAwbWin.AccEnhanceRatio = acc_enh_ratio;
            if (!nBlkNumY)
            {
                nBlkNumY = 2;
            }
            pIspChDatas->_stIspCfgAttr.tAwbWin.u2BlkVaild_x = (MS_U16)nBlkNumX;
            pIspChDatas->_stIspCfgAttr.tAwbWin.u2BlkVaild_y = (MS_U16)nBlkNumY;
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
            s32Val = 0;
        }
        else
        {
            s32Val = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAwbWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect)
{
    DRV_ISP_HANDLE stHandle;
    u32 u32InHeight;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;
    u32 u32InWidth;
    u8 u8Vals[20];

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    stHandle = DRV_ISP_GetHandle(nDevId);
    if (((!pIspChDatas) || (pIspChDatas->_bIspChnEn == 0)) ||
        (stHandle == (DRV_ISP_HANDLE)0))
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    else
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 0x10) == 0)
        {
            CamOsMemcpy(u8Vals, &pIspChDatas->_stIspCfgAttr.tAwbWinCrop, 0x10);
            u32InWidth = (u32)pIspChDatas->_stIspCfgAttr.u16InWidth;
            u32InHeight = (u32)pIspChDatas->_stIspCfgAttr.u16InHeight;
            pIspChDatas->_stIspCfgAttr.tAwbWinCrop.x = u32InWidth * pstRect->x >> 10;
            pIspChDatas->_stIspCfgAttr.tAwbWinCrop.y = u32InHeight * pstRect->y >> 10;
            pIspChDatas->_stIspCfgAttr.tAwbWinCrop.w = u32InWidth * pstRect->w >> 10;
            pIspChDatas->_stIspCfgAttr.tAwbWinCrop.h = u32InHeight * pstRect->h >> 10;
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAwbWinBlock(u32 nDevId, int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pIspChDatas != NULL)) && (stHandle != (DRV_ISP_HANDLE)0)) && (((pnBlkNumX != NULL && (pnBlkNumY != NULL)) && (pacc_enh_ratio != NULL))))
    {
        s32Val = 0;
        *pnBlkNumX = (u32)pIspChDatas->_stIspCfgAttr.tAwbWin.u2BlkVaild_x;
        *pnBlkNumY = (u32)pIspChDatas->_stIspCfgAttr.tAwbWin.u2BlkVaild_y;
        *pacc_enh_ratio = pIspChDatas->_stIspCfgAttr.tAwbWin.AccEnhanceRatio;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetHistoWins(u32 nDevId, int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin)
{
    DRV_ISP_HANDLE stHandle;
    int s32Val;
    MS_U32 u32BypassCus3A;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stHandle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 4) && (pHistoWin != NULL)) &&
         (pIspChDatas != NULL)) &&
        (stHandle != (DRV_ISP_HANDLE)0))
    {
        u32BypassCus3A = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((u32BypassCus3A & 8) == 0)
        {
            pIspChDatas->_bIsRunStateExecIspPipe = 0x01;
            s32Val = 0;
        }
        else
        {
            s32Val = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetHistoWins(u32 nDevId, int nCh, MS_CAM_AE_HIST_WIN *pHistoWin)
{
    CommonIspChData_t *pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    DRV_ISP_HANDLE handle = DRV_ISP_GetHandle(nDevId);
    ISP_HISTO_WIN tWin = {0};
    int ret;

    if (nCh >= 4 || !pHistoWin || !pIspChData || !handle)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChData);
        return -1;
    }
    ret = DRV_ISP_GetHistoWins(handle, &tWin, pHistoWin->u2WinIdx);
    if (!ret)
    {
        pHistoWin->u2Stawin_x_offset = tWin.u2Stawin_x_offset;
        pHistoWin->u2Stawin_x_size = tWin.u2Stawin_x_size;
        pHistoWin->u2Stawin_y_offset = tWin.u2Stawin_y_offset;
        pHistoWin->u2Stawin_y_size = tWin.u2Stawin_y_size;
    }
    else
    {
        pHistoWin->u2Stawin_x_offset = 0;
        pHistoWin->u2Stawin_x_size = 0;
        pHistoWin->u2Stawin_y_offset = 0;
        pHistoWin->u2Stawin_y_size = 0;
    }
    return ret;
}

int CameraSetAeStatsPostProcessing(u32 nDevId, int nCh, CameraAeStatsPostProcessing_e eAeStatsPostProcessing)
{
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (nCh < 4 && pIspChDatas != NULL)
    {
        if (eAeStatsPostProcessing < E_CAMERA_AE_STATS_PP_TYPE_MAX)
        {
            return 0;
        }
        ISPMID_ERR("[%s] Error, eAeStatsPostProcessing = %d out of range\n", __FUNCTION__, eAeStatsPostProcessing);
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
    }
    return -1;
}

int CameraSetAwbStatsPostProcessing(u32 nDevId, int nCh, CameraAwbStatsPostProcessing_e eAwbStatsPostProcessing)
{
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (nCh < 4 && pIspChDatas != NULL)
    {
        if (eAwbStatsPostProcessing < E_CAMERA_AWB_STATS_PP_TYPE_MAX)
        {
            return 0;
        }
        ISPMID_ERR("[%s] Error, eAwbStatsPostProcessing = %d out of range\n", __FUNCTION__, eAwbStatsPostProcessing);
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
    }
    return -1;
}

int LIBCAMERA_CameraIspGetAfCurStatus(u32 nDevId, int nCh, CusAFInfo_t *pStatus)
{
    u32 uVar1;
    MS_U32 MVar2;
    MI_S32 MVar3;
    int iVar4;
    CommonIspChData_t *v3;
    u32 nCurPos;
    u32 nMaxPos;
    u32 nMinPos;

    iVar4 = 0;
    nCurPos = 0;
    nMaxPos = 0;
    nMinPos = 0;
    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (v3 != NULL)) && (pStatus != NULL))
    {
        MVar2 = COMMON_ISP_GetVifChBySensorId(v3->_uIspSensorBindId);
        MVar3 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_VcmGetCurPos(MVar2,&nCurPos);
        if ((-1 < MVar3) && (MVar3 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_VcmGetMinMaxPos(MVar2,&nMinPos,&nMaxPos), -1 < MVar3))
        {
            pStatus->CurPos = nCurPos;
            pStatus->MinPos = nMinPos;
            pStatus->MaxPos = nMaxPos;
            goto LAB_6002d4e2;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetAfCurStatus",nDevId,nCh,v3);
    }
    iVar4 = -1;
LAB_6002d4e2:
    return iVar4;
}

int LIBCAMERA_CameraIspSetAfParam(u32 nDevId, int nCh, CusAfResult_t *pInput)
{
    u32 uVar1;
    int iVar2;
    MS_U32 MVar3;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (v3 != NULL)) && (pInput != NULL))
    {
        MVar3 = COMMON_ISP_GetVifChBySensorId(v3->_uIspSensorBindId);
        if (((v3->_uIspCus3aFlag & 0x40) == 0) || (pInput->Change == 0))
        {
            iVar2 = 0;
        }
        else
        {
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_VcmSetPos(MVar3,pInput->NextPos);
            iVar2 = 0;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspSetAfParam",nDevId,nCh,v3);
        iVar2 = -1;
    }
    return iVar2;
}

int LIBCAMERA_CameraIspGetInputSize(u32 nDevId, int nCh, MS_CAM_AE_AWB_CROP_SIZE *pSize)
{
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pIspChDatas != NULL)) &&
        (pSize != NULL))
    {
        s32Val = 0;
        pSize->u2CropW = pIspChDatas->_stIspCfgAttr.u16IQWidth;
        pSize->u2CropH = pIspChDatas->_stIspCfgAttr.u16IQHeight;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAeOpMode(u32 nDevId, int nCh, CusAeOpMode_e eAeOpMode)
{
    u32 u32Val;
    int s32Val;
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (nCh < 4 && pIspChDatas != NULL)
    {
        pIspChDatas->eAeOpMode = eAeOpMode;
        u32Val = IspLogGetEn();
        s32Val = 0;
        if ((u32Val & 1) != 0)
        {
            CamOsPrintf("%s Mode:%d\n", __FUNCTION__, pIspChDatas->eAeOpMode);
            s32Val = 0;
        }
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChDatas);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSensorI2cRead(u32 nDevId, uint nCh, CusSensorI2cParam_t *ptI2cParam)
{
    MS_BOOL bRet;
    int s32Val;
    CommonIspChData_t *pIspChDatas;
    SensorI2cParam_t stSensorI2cParam;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pIspChDatas != NULL)) &&
        (bRet = COMMON_ISP_SensorBindExist(pIspChDatas->_uIspSensorBindId), bRet != 0))
    {
        CamOsMemcpy(&stSensorI2cParam, ptI2cParam, 0x18);
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_I2cRead(pIspChDatas->_uIspSensorBindId, &stSensorI2cParam);
        s32Val = 0;
        ptI2cParam->u32Data = stSensorI2cParam.u32Data;
    }
    else
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSensorI2cWrite(u32 nDevId, uint nCh, CusSensorI2cParam_t *ptI2cParam)
{
    MS_BOOL bRet;
    int s32Val;
    CommonIspChData_t *pIspChDatas;
    SensorI2cParam_t stSensorI2cParam;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pIspChDatas != NULL)) &&
        (bRet = COMMON_ISP_SensorBindExist(pIspChDatas->_uIspSensorBindId), bRet != 0))
    {
        CamOsMemcpy(&stSensorI2cParam, ptI2cParam, 0x18);
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_I2cWrite(pIspChDatas->_uIspSensorBindId, &stSensorI2cParam);
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        s32Val = -1;
    }
    return s32Val;
}

void CameraDebugSetSensorFPS(u32 nSnrId, u32 nVifCh, uint nFps)
{
    if (!(g_nIspDbgSkipFuncFlag & 1))
    {
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetFPS(nSnrId, nFps);
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify(nVifCh, E_SENSOR_FRAME_ACTIVE);
        return;
    }
}

void CameraDebugSetControlFlag(u32 nDevId, int nCh, u32 nItem, unsigned char bEn)
{
    u32 u32Val;
    u32 u32Val2;
    CommonIspChData_t *pIspChDatas;

    u32Val = 1 << (nItem & 0xff);
    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (!pIspChDatas)
    {
        if (!bEn)
        {
            u32Val = g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] & ~u32Val;
        }
        else
        {
            u32Val = g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] | u32Val;
        }
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = u32Val | 0x80000000;
        if (!(IspLogGetEn() & 1))
        {
            return;
        }
        u32Val2 = g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh];
        pIspChDatas = NULL;
    }
    else
    {
        if (!bEn)
        {
            u32Val2 = pIspChDatas->_uIspCtrlFlag & ~u32Val;
        }
        else
        {
            u32Val2 = pIspChDatas->_uIspCtrlFlag | u32Val;
        }
        pIspChDatas->_uIspCtrlFlag = u32Val2;
        if (!(IspLogGetEn() & 1))
        {
            return;
        }
        u32Val2 = pIspChDatas->_uIspCtrlFlag;
    }
    CamOsPrintf("[%d][%d] pIspChData:[%p], nCtrlFlag = 0x%x\n", nDevId, nCh, pIspChDatas, u32Val2);
}

void CameraDebugAE(u32 nDevId, int nCh, int cmd, int val)
{
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((!pIspChDatas) || (pIspChDatas->_bIspChnEn == 0))
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pIspChDatas);
            return;
        }
    }
    else if ((u32)(cmd * 4) < 8)
    {
        *(int *)((int)(&pIspChDatas->tAe.tAeOutput + 1) + 0x4c + cmd * 4 - 0x4c) = val;
    }
    else
    {
        if (IspLogGetEn() & 1)
        {
            CamOsPrintf("[DbgAE] cmd out of range!!\n");
            return;
        }
    }
}

void CameraDebugAWB(u32 nDevId, int nCh, int cmd, int val)
{
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((!pIspChDatas) || (pIspChDatas->_bIspChnEn == 0))
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pIspChDatas);
            return;
        }
    }
    else if ((u32)(cmd * 4) < 0x14)
    {
        *(int *)((int)(&pIspChDatas->tAwb.tAwbOutput + 1) + 0x30 + cmd * 4 - 0x30) = val;
    }
    else
    {
        if (IspLogGetEn() & 1)
        {
            CamOsPrintf("[DbgAWB] cmd out of range!!\n");
            return;
        }
    }
}

void CameraDebugAF(int nCh, int cmd, int val)
{
}

void CameraDebugIQ(u32 nDevId, int nCh, int cmd, int val)
{
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((!pIspChDatas) || (pIspChDatas->_bIspChnEn == 0))
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pIspChDatas);
            return;
        }
    }
    else if ((u32)(cmd * 4) < 0x98)
    {
        (&((IQDEBUG_t *)(&pIspChDatas->tIq[pIspChDatas->_uIspIqActIndex].tIqOutput + 1))->IQ_DEBUG_ENABLE_IQ)[cmd] = val;
    }
    else
    {
        if (IspLogGetEn() & 1)
        {
            CamOsPrintf("[DbgIQ] cmd out of range!!\n");
            return;
        }
    }
}

unsigned int CameraIsp_GetVifHdrChOffset(void)
{
    return DRV_ISP_VifGetHdrChOffset();
}

void LIBCAMERA_CmdqRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask)
{
    u32 uVar1;
    MS_S32 v0;

    if (nDevId == 0)
    {
        v0 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_WriteRegCmdqMask) (g_stCommonIspDev[0]._pstIspCurCmdqHnd,uRiuAddr,uVal,nMask);
        if ((v0 != 0) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        {
            CamOsPrintf("CmdQ LIBCAMERA_CmdqRegWM error %d\n",v0);
            return;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n","LIBCAMERA_CmdqRegWM",nDevId,1);
            return;
        }
    }
}

void LIBCAMERA_CmdqRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal)
{
    u32 uVar1;
    MS_S32 v0;

    if (nDevId == 0)
    {
        v0 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_WriteRegCmdq) (g_stCommonIspDev[0]._pstIspCurCmdqHnd,uRiuAddr,uVal);
        if ((v0 != 0) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        {
            CamOsPrintf("CmdQ LIBCAMERA_CmdqRegW error %d\n",v0);
            return;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n","LIBCAMERA_CmdqRegW",nDevId,1);
            return;
        }
    }
}

uint LIBCAMERA_CmdqRegWMaskMulti(uint nDevId, IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, ushort u16Size)
{
    MS_U32 stMSU32;

    if (!nDevId)
    {
        stMSU32 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_WriteRegCmdqMaskMulti)(g_stCommonIspDev[0]._pstIspCurCmdqHnd, pMultiCmdBufAddr, u16Size);
        if (u16Size != stMSU32)
        {
            ISPMID_ERR("CmdQ LIBCAMERA_CmdqRegWMaskMulti error %d\n", stMSU32);
        }
    }
    else
    {
        ISPMID_ERR("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, 1);
        stMSU32 = -1;
    }
    return stMSU32;
}

int LIBCAMERA_CmdqPollWait(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal, ushort uMask, uint u32TimeNs)
{
    MS_S32 stMSS32;

    if (!nDevId)
    {
        stMSS32 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_CmdqPollRegBits)(g_stCommonIspDev[0]._pstIspCurCmdqHnd, uRiuAddr, uVal, uMask, 0x01);
        if (stMSS32)
        {
            ISPMID_ERR("CmdQ LIBCAMERA_CmdqRegW error %d\n", stMSS32);
        }
    }
    else
    {
        ISPMID_ERR("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, 1);
        stMSS32 = -1;
    }
    return stMSS32;
}

void LIBCAMERA_CmdqDelay(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uTimeNs)
{
    u32 uVar1;
    MS_S32 v0;

    if (nDevId == 0)
    {
        v0 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_CmdDelay) (g_stCommonIspDev[0]._pstIspCurCmdqHnd,uTimeNs);
        if ((v0 != 0) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        {
            CamOsPrintf("LIBCAMERA_CmdqDelay error %d\n",v0);
            return;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n","LIBCAMERA_CmdqDelay",nDevId,1);
            return;
        }
    }
}

void LIBCAMERA_CmdqBufModeRegWM(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal, ushort nMask)
{
    void *pVirtAddr;
    u32 u32Val2;

    if (!nDevId)
    {
        if (g_stCommonIspDev[0].hIspCmdqBufPoolHnd != (BufPoolHandle)0)
        {
            if (g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                    [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] <
                g_stCommonIspDev[0].u32IspCmdqBufPoolUnitSize >> 3)
            {
                pVirtAddr = BufGetVirtAddr(g_stCommonIspDev[0].hIspCmdqBufWorkingHnd
                                          [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex]);
                u32Val2 = g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                              [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex];
                *(u32 *)((int)pVirtAddr + u32Val2 * 8) = uRiuAddr;
                *(u16 *)((int)pVirtAddr + u32Val2 * 8 + 4) = uVal;
                *(u16 *)((int)pVirtAddr + u32Val2 * 8 + 6) = nMask;
                u32Val2 = g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex;
                g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                    [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] =
                    g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                        [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] +
                    1;
                g_stCommonIspDev[0].bIspCmdqBufWorkingDirtyStatus[u32Val2] = 0x01;
            }
            else
            {
                if (IspLogGetEn() & 2)
                {
                    CamOsPrintf("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
                    return;
                }
            }
        }
    }
    else
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__,
                        nDevId, 1);
            return;
        }
    }
}

void LIBCAMERA_CmdqBufModeRegW(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal)
{
    void *pVirtAddr;
    u32 u32Val2;

    if (!nDevId)
    {
        if (g_stCommonIspDev[0].hIspCmdqBufPoolHnd != (BufPoolHandle)0)
        {
            if (g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                    [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] <
                g_stCommonIspDev[0].u32IspCmdqBufPoolUnitSize >> 3)
            {
                pVirtAddr = BufGetVirtAddr(g_stCommonIspDev[0].hIspCmdqBufWorkingHnd
                                          [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex]);
                u32Val2 = g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                              [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex];
                *(u32 *)((int)pVirtAddr + u32Val2 * 8) = uRiuAddr;
                *(u16 *)((int)pVirtAddr + u32Val2 * 8 + 4) = uVal;
                *(u16 *)((int)pVirtAddr + u32Val2 * 8 + 6) = 0xffff;
                u32Val2 = g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex;
                g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                    [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] =
                    g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                        [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] +
                    1;
                g_stCommonIspDev[0].bIspCmdqBufWorkingDirtyStatus[u32Val2] = 0x01;
            }
            else
            {
                if (IspLogGetEn() & 2)
                {
                    CamOsPrintf("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
                    return;
                }
            }
        }
    }
    else
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__,
                        nDevId, 1);
            return;
        }
    }
}

uint LIBCAMERA_CmdqBufModeRegWMaskMulti(uint nDevId, IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, ushort u16Size)
{
    u32 u32IspCmdqBufWorkingHndIndex2;
    u32 u32Val2;
    void *pVirtAddr;
    u32 u32Val3;
    u32 u32Val4;

    u32Val4 = (u32)u16Size;
    if (!nDevId)
    {
        u32Val2 = 0;
        if (g_stCommonIspDev[0].hIspCmdqBufPoolHnd != (BufPoolHandle)0)
        {
            u32Val3 = g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                          [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] +
                      u32Val4;
            if (u32Val3 < g_stCommonIspDev[0].u32IspCmdqBufPoolUnitSize >> 3)
            {
                pVirtAddr = BufGetVirtAddr(g_stCommonIspDev[0].hIspCmdqBufWorkingHnd
                                          [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex]);
                CamOsMemcpy((void *)((int)pVirtAddr +
                                     g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                                             [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] *
                                         8),
                            pMultiCmdBufAddr, u32Val4 << 3);
                u32IspCmdqBufWorkingHndIndex2 = g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex;
                g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                    [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] =
                    g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                        [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] +
                    u32Val4;
                g_stCommonIspDev[0].bIspCmdqBufWorkingDirtyStatus[u32IspCmdqBufWorkingHndIndex2] = 0x01;
            }
            else
            {
                ISPMID_ERR("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, 1);
        u32Val2 = -1;
    }
    return u32Val2;
}

static s32 _LIBCAMERA_IspMidMemAlloc(u32 nDevId, u8 *pu8Name, u32 nSize, u64 *pPtr)
{
    ss_phys_addr_t pPtr_00;
    ss_miu_addr_t stssmiuaddr;

    pPtr_00 = CamOsContiguousMemAlloc(nSize);
    stssmiuaddr = CamOsMemPhysToMiu(pPtr_00);
    *pPtr = stssmiuaddr;
    return 0;
}

int CameraGetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata)
{
    u32 uVar1;
    int iVar2;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pdata != NULL)) && (v3 != NULL))
    {
        iVar2 = 0;
        *pdata = v3->_stIspCfgAttr.histoSource.select;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n","CameraGetHISTO_Source",nDevId, nCh,v3);
        iVar2 = -1;
    }
    return iVar2;
}

static s32 _LIBCAMERA_IspMidMemFree(u32 nDevId, u64 u64MiuAddr)
{
    CamOsRet_e stCamOsRete;
    ss_phys_addr_t tPhysAddr;

    tPhysAddr = CamOsMemMiuToPhys(u64MiuAddr);
    stCamOsRete = CamOsContiguousMemRelease(tPhysAddr);
    return -(u32)(stCamOsRete != CAM_OS_OK);
}

static void *_LIBCAMERA_IspMidMemMap(u64 u64MiuAddr, u32 u32Size, u8 bCache)
{
    void *pVal;
    ss_phys_addr_t pPhyPtr;

    pPhyPtr = CamOsMemMiuToPhys(u64MiuAddr);
    pVal = CamOsMemMap(pPhyPtr, u32Size, bCache);
    return pVal;
}

static void _LIBCAMERA_IspMidMemUnmap(void *pVirtAddr)
{
    CamOsMemUnmap(pVirtAddr, 0);
}

static s32 _LIBCAMERA_IspMidMemFlushCache(void *pVirtAddr, u32 u32Size)
{
    CamOsMemFlush(pVirtAddr, u32Size);
    return 0;
}

void CameraOS_MutexLock(u32 nDevId)
{
    if (g_Ispmid_globallock_Inited[nDevId] != 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[nDevId].stIspMutexLock);
        return;
    }
}

void CameraOS_MutexUnlock(u32 nDevId)
{
    if (g_Ispmid_globallock_Inited[nDevId] != 0)
    {
        CamOsMutexUnlock(&g_stCommonIspDev[nDevId].stIspMutexLock);
        return;
    }
}

void LIBCAMERA_IspMidEarlyInit(void)
{
    u32 uVar1;
    DrvIspHandle_t *handle;

    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("[%s] ==================== >>>>>>>>>>\n","LIBCAMERA_IspMidEarlyInit");
    CamOsMemset(g_u32Wdma2IspDevIdMap,0,0xc);
    CamOsMemset(&g_stCommonIspSysInfo,0,0x1fd4);
    CamOsMemset(g_stCommonIspDev,0,0x168);
    CamOsMutexInit(&g_stCommonIspDev[0].stIspMutexLock);
    g_Ispmid_globallock_Inited[0] = 1;
    g_stCommonIspDev[0].hProcFrameQueueHnd = IspFrameCtxtRingBufCreate(0x60,0x20);
    g_stCommonIspDev[0]._stIspMemAlloc.alloc = _LIBCAMERA_IspMidMemAlloc;
    g_stCommonIspDev[0]._stIspMemAlloc.free = _LIBCAMERA_IspMidMemFree;
    g_stCommonIspDev[0]._stIspMemAlloc.map = _LIBCAMERA_IspMidMemMap;
    g_stCommonIspDev[0]._stIspMemAlloc.unmap = _LIBCAMERA_IspMidMemUnmap;
    g_stCommonIspDev[0]._stIspMemAlloc.flush_cache = _LIBCAMERA_IspMidMemFlushCache;
    g_stCommonIspDev[0]._uIspCtrlFlags[0] = 0x7f;
    g_stCommonIspDev[0]._uIspCtrlFlags[1] = 0x7f;
    g_stCommonIspDev[0]._uIspCtrlFlags[2] = 0x7f;
    g_stCommonIspDev[0]._uIspCtrlFlags[3] = 0x7f;
    handle = DRV_ISP_GetHandle(0);
    DRV_ISP_PowerOff(0,handle,0);
    _LIBCAMERA_IspMidReadChipInfo();
}

void LIBCAMERA_IspMidFinalRelease(void)
{
    IspFrameCtxtRingBufRelease(g_stCommonIspDev[0].hProcFrameQueueHnd);
    CamOsMutexDestroy(&g_stCommonIspDev[0].stIspMutexLock);
    g_Ispmid_globallock_Inited[0] = 0;
    CamOsMemset(g_u32Wdma2IspDevIdMap,0,0xc);
    CamOsMemset(&g_stCommonIspSysInfo,0,0x1fd4);
}

int LIBCAMERA_CameraIspGetAeCurStatus(u32 nDevId, int nCh, CusAEInfo_t *pStatus)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    char *p0;
    MI_S32 MVar4;
    u32 uVar5;
    CameraSync3AType_e CVar6;
    CameraAeStatsPostProcessing_e CVar7;
    CommonIspChData_t *pChData;
    int iVar8;
    int iVar9;
    CommonIspChData_t **ppCVar10;
    u32 u32Fps;

    pChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    u32Fps = 0;
    iVar9 = nCh;
    if (((nCh < 4) && (pChData != NULL)) && (pStatus != NULL))
    {
        iVar3 = 0;
        if ((pChData->_uIspCtrlFlag & 0x10) == 0)
            goto LAB_6002c7ac;
        *(u8 *)&pStatus->hist1 = 0;
        *(u8 *)((int)&pStatus->hist1 + 1) = 0;
        *(u8 *)((int)&pStatus->hist1 + 2) = 0;
        *(u8 *)((int)&pStatus->hist1 + 3) = 0;
        *(u8 *)&pStatus->hist2 = 0;
        *(u8 *)((int)&pStatus->hist2 + 1) = 0;
        *(u8 *)((int)&pStatus->hist2 + 2) = 0;
        *(u8 *)((int)&pStatus->hist2 + 3) = 0;
        *(u8 *)&pStatus->avgs = 0;
        *(u8 *)((int)&pStatus->avgs + 1) = 0;
        *(u8 *)((int)&pStatus->avgs + 2) = 0;
        *(u8 *)((int)&pStatus->avgs + 3) = 0;
        pStatus->AvgBlkX = (u32)pChData->_stIspCfgAttr.tAeWin.u2BlkNum_x;
        pStatus->AvgBlkY = (u32)pChData->_stIspCfgAttr.tAeWin.u2BlkNum_y;
        pStatus->Shutter = pChData->tAe.tAeOutput.Shutter;
        pStatus->SensorGain = pChData->tAe.tAeOutput.SensorGain;
        pStatus->IspGain = pChData->tAe.tAeOutput.IspGain;
        pStatus->ShutterHDRShort = pChData->tAe.tAeOutput.ShutterHDR;
        pStatus->SensorGainHDRShort = pChData->tAe.tAeOutput.SensorGainHDR;
        pStatus->IspGainHDRShort = pChData->tAe.tAeOutput.IspGainHDR;
        pStatus->PreAvgY = pChData->tAe.tAeOutput.AvgYx10;
        pStatus->FNx10 = (u32)pChData->tAe.tAeOutput.FNx10;
        MVar1 = COMMON_ISP_SensorBindExist(pChData->_uIspSensorBindId);
        if (MVar1 == 1)
        {
            MVar4 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetFPS(pChData->_uIspSensorBindId,&u32Fps);
            if (MVar4 != 0)
            {
                uVar2 = IspLogGetEn();
                if ((int)(uVar2 << 0x1f) < 0)
                    CamOsPrintf("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
                uVar2 = IspLogGetEn();
                if ((int)(uVar2 << 0x1f) < 0)
                {
                    pChData = (CommonIspChData_t *)pChData->_uIspSensorBindId;
                    nDevId = 0x1987;
                    p0 = "%s, line:%d DRV_SENSOR_IF_GetFPS error (Channel, SensorPadID) = (%d, %d)!\n";
                    goto LAB_6002c7c6;
                }
                goto LAB_6002c7a8;
            }
            pStatus->CurFPS = u32Fps;
        }
        else
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
                CamOsPrintf("\n%s, Sensor bind id:%d is not exist!!!!!! \n", "LIBCAMERA_CameraIspGetAeCurStatus",pChData->_uIspSensorBindId);
            *(u8 *)((int)&pStatus->CurFPS + 1) = 0;
            *(u8 *)&pStatus->CurFPS = 0x1e;
            *(u8 *)((int)&pStatus->CurFPS + 2) = 0;
            *(u8 *)((int)&pStatus->CurFPS + 3) = 0;
        }
        LIBCAMERA_CameraIspAlgoGetAeHdrModeBySensorGainShutter(pChData->_stIspSnrInfo.nAEGainCtrlNum,pChData->_stIspSnrInfo.nAEShutterCtrlNum, (s8)pChData->_eIspRunMode,&pStatus->HDRCtlMode);
        pStatus->PreWeightY = pChData->tAe.tAeOutput.CurYx10;
        MVar1 = COMMON_ISP_IsSync3aMode(pChData->eSync3aGroupId);
        if (MVar1 == 0)
        {
            *(u8 *)&pStatus->nChSync3AType = 0;
            *(u8 *)((int)&pStatus->nChSync3AType + 1) = 0;
            *(u8 *)((int)&pStatus->nChSync3AType + 2) = 0;
            *(u8 *)((int)&pStatus->nChSync3AType + 3) = 0;
            pStatus->nGroupSyncChNum = 0;
            *(u8 *)&pStatus->nAeStatsPostProcessing = 0;
            *(u8 *)((int)&pStatus->nAeStatsPostProcessing + 1) = 0;
            *(u8 *)((int)&pStatus->nAeStatsPostProcessing + 2) = 0;
            *(u8 *)((int)&pStatus->nAeStatsPostProcessing + 3) = 0;
        }
        else
        {
            CVar6 = pChData->eSync3aType;
            iVar9 = 0;
            pStatus->nChSync3AType = CVar6;
            if ((int)(CVar6 << 0x1f) < 0)
            {
                CVar7 = pChData->eAeStatsPostProcessing;
            }
            else
                CVar7 = E_CAMERA_AE_STATS_PP_TYPE_SEP;
            pStatus->nAeStatsPostProcessing = CVar7;
            iVar3 = 0;
            ppCVar10 = g_stCommonIspDev[0]._pIspChDatas;
            do
            {
                MVar1 = COMMON_ISP_IsSameSync3aGroup(pChData->eSync3aGroupId,*ppCVar10);
                iVar8 = iVar3;
                if (MVar1 != 0)
                {
                    iVar8 = iVar3 + 1;
                    pStatus->stSync3AChMap[iVar3].nDevId = 0;
                    pStatus->stSync3AChMap[iVar3].nCh = (MI_U8)iVar9;
                }
                iVar9 = iVar9 + 1;
                iVar3 = iVar8;
                ppCVar10 = ppCVar10 + 1;
            } while (iVar9 != 4);
            pStatus->nGroupSyncChNum = (MI_U8)iVar8;
        }
        uVar5 = _IspGetDelayValidStatsFrame(pChData);
        pStatus->u32SensorDelayValidStatsFrame = uVar5;
        iVar3 = 0;
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            p0 = "[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n";
        LAB_6002c7c6:
            CamOsPrintf(p0,"LIBCAMERA_CameraIspGetAeCurStatus",nDevId,nCh,pChData,iVar9);
        }
    LAB_6002c7a8:
        iVar3 = -1;
    }
LAB_6002c7ac:
    return iVar3;
}

int LIBCAMERA_CameraIspSetAeParam(u32 nDevId, int nCh, CusAEResult_t *pInput)
{
    u64 uVar1;
    s64 lVar2;
    MS_BOOL MVar3;
    u32 uVar4;
    int iVar5;
    MS_U32 nVifCh;
    MS_U32 nSensorID;
    u32 uVar6;
    CommonIspChData_t *pIspChData;
    int iVar7;
    u32 uVar8;
    u32 uVar9;
    MI_BOOL bVar10;
    u64 uVar11;

    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pIspChData != NULL)) && (pInput != NULL))
    {
        iVar5 = 0;
        if (((pIspChData->_uIspCtrlFlag & 0x10) != 0) && (iVar5 = 0, (pIspChData->_uIspCus3aFlag & 0x10) != 0))
        {
            if (pIspChData->_bIspChnEn == 0)
            {
                uVar4 = IspLogGetEn();
                if ((int)(uVar4 << 0x1f) < 0)
                    CamOsPrintf("[%s]Early update s:%d,g:%d\n","LIBCAMERA_CameraIspSetAeParam",pInput->Shutter ,pInput->SensorGain);
                pIspChData->tAe.tAeOutput.Shutter = pInput->Shutter;
                pIspChData->tAe.tAeOutput.SensorGain = pInput->SensorGain;
            }
            else
            {
                nVifCh = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
                iVar5 = 0;
                if (pInput->Change != 0)
                {
                    MVar3 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
                    if (MVar3 == 1)
                    {
                        uVar4 = pInput->Shutter;
                        if ((pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE) && (pInput->Change == 2))
                        {
                            uVar6 = pIspChData->tAe.tAeOutput.IspGain;
                            lVar2 = (u64)pInput->SensorGain * (u64)uVar4 * 0x400;
                            uVar8 = (u32)lVar2;
                            uVar9 = (u32)((u64)lVar2 >> 0x20);
                            uVar11 = (u64)pIspChData->tAe.tAeOutput.SensorGain * (u64)pIspChData->tAe.tAeOutput.Shutter;
                            uVar1 = (uVar11 & 0xffffffff) * (u64)uVar6;
                            iVar7 = uVar6 * (int)(uVar11 >> 0x20) + (int)(uVar1 >> 0x20);
                            lVar2 = (uVar1 & 0xffffffff) * 0x7d;
                            uVar11 = ((u64)((((u64)(u32)(iVar7 * 0x7d + (int)((u64)lVar2 >> 0x20)) << 32) | (u32)((int)lVar2))) / (u64)(100));
                            uVar6 = (u32)(uVar11 >> 0x20);
                            bVar10 = uVar9 <= uVar6;
                            if (uVar6 == uVar9)
                                bVar10 = uVar8 <= (u32)uVar11;
                            iVar5 = 1;
                            if (bVar10)
                            {
                                lVar2 = (uVar1 & 0xffffffff) * 0x4b;
                                uVar11 = ((u64)((((u64)(u32)(iVar7 * 0x4b + (int)((u64)lVar2 >> 0x20)) << 32) | (u32)((int)lVar2))) / (u64)(100));
                                uVar6 = (u32)(uVar11 >> 0x20);
                                bVar10 = uVar6 <= uVar9;
                                if (uVar9 == uVar6)
                                    bVar10 = (u32)uVar11 <= uVar8;
                                if (bVar10)
                                {
                                    iVar5 = 0;
                                }
                                else
                                    iVar5 = 1;
                            }
                        }
                        else
                            iVar5 = 0;
                        pIspChData->tAe.tAeOutput.Shutter = uVar4;
                        pIspChData->tAe.tAeOutput.SensorGain = pInput->SensorGain;
                        pIspChData->tAe.tAeOutput.ShutterHDR = pInput->ShutterHdrShort;
                        pIspChData->tAe.tAeOutput.SensorGainHDR = pInput->SensorGainHdrShort;
                    }
                    else
                        iVar5 = 0;
                    nSensorID = pIspChData->_uIspSensorBindId;
                    pIspChData->tAe.tAeOutput.IspGain = pInput->IspGain;
                    pIspChData->tAe.tAeOutput.IspGainHDR = pInput->IspGainHdrShort;
                    pIspChData->tAe.tAeOutput.HdrRatio = pInput->HdrRatio;
                    pIspChData->tAe.tAeOutput.HdrRatio1 = pInput->HdrRatio1;
                    pIspChData->tAe.tAeOutput.IsStable = MS_FALSE;
                    pIspChData->tAe.tAeOutput.IsReachBoundary = MS_FALSE;
                    pIspChData->tAe.tAeOutput.HistMaxY = 0;
                    pIspChData->tAe.tAeOutput.Reserved = 0;
                    pIspChData->tAe.tAeOutput.HdrRatio = pInput->HdrRatio;
                    pIspChData->tAe.tAeOutput.HdrRatio1 = pInput->HdrRatio1;
                    pIspChData->tAe.tAeOutput.Change = pInput->Change;
                    pIspChData->tAe.tAeOutput.FNx10 = (MS_U16)pInput->FNx10;
                    pIspChData->tAe.tAeOutput.DebandFPS = pInput->DebandFPS;
                    pIspChData->tAe.tAeOutput.CurYx10 = pInput->WeightY;
                    pIspChData->tAe.tAeOutput.GMBlendRatio = pInput->GMBlendRatio;
                    MVar3 = COMMON_ISP_SensorBindExist(nSensorID);
                    if (MVar3 == 1)
                        LIBCAMERA_CameraIspSensorShutterGainCompensation(nVifCh,pIspChData);
                }
                pIspChData->tAe.tAeOutput.i4BVx16384 = pInput->i4BVx16384;
                pIspChData->tAe.tAeOutput.CurYx10 = pInput->AvgY * 10;
                pIspChData->tAe.tAeOutput.AvgYx10 = pInput->AvgY * 10;
                pIspChData->tAe.tAeOutput.CurY1x10 = pInput->AvgY * 10;
                pIspChData->tAe.tAeOutput.AvgY1x10 = pInput->AvgY * 10;
                if ((pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE) && (pInput->Change == 2))
                {
                    uVar4 = IspLogGetEn();
                    if ((int)(uVar4 << 0x1f) < 0)
                        CamOsPrintf("%s Mode:%d Change:%d AvgY:%d S:%d G:%d reset3dnr:%d\n", "LIBCAMERA_CameraIspSetAeParam",pIspChData->eAeOpMode,pInput->Change, pInput->AvgY,pInput->Shutter,pInput->SensorGain,iVar5);
                    COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, g_stCommonIspDev[pIspChData->_uIspDevId]._pstIspLocalCmdqHnd, E_ISP_CMDQ_IF_CB_CMDQ);
                    if (iVar5 != 0)
                    {
                        *(u32 *)&pIspChData->_u64IspFrameCount = 1;
                        *(u32 *)((int)&pIspChData->_u64IspFrameCount + 4) = 0;
                        pIspChData->_u32IspPipeAction = (pIspChData->_u32IspPipeAction & 0xfffffff3) | 0x13;
                        COMMON_ISP_WdrUpdate(pIspChData);
                        COMMON_ISP_3dnrEnable(pIspChData,E_ISP_STATE_RUNTIME);
                        HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,0, (u16)pIspChData->_u64IspFrameCount);
                    }
                    COMMON_ISP_ProcFrameIQ(pIspChData,E_ISP_STATE_SET_AWB);
                    COMMON_ISP_CmdqBuffKick(pIspChData->_uIspDevId);
                }
                else
                {
                    COMMON_ISP_ProcFrameIQ(pIspChData,E_ISP_STATE_SET_AE);
                    pIspChData->u32DoAeCount = pIspChData->u32DoAeCount + 1;
                }
            }
            iVar5 = 0;
        }
    }
    else
    {
        uVar4 = IspLogGetEn();
        if ((int)(uVar4 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspSetAeParam",nDevId,nCh,pIspChData);
        iVar5 = -1;
    }
    return iVar5;
}

int LIBCAMERA_CameraIspImageStoreGetResolution(u32 nDevId, u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth)
{
    CommonIspChData_t *pIspChDatas;
    u32 u32Val2;
    MS_U32 stMSU32;
    ISP_DATAPRECISION stISPDATAPRECISION;

    *pu32width = 0;
    *pu32height = 0;
    if (u32channel > 0x3)
    {
        if (!(IspLogGetEn() & 2))
        {
            return -1;
        }
        u32Val2 = 0xff5;
    next:
        CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, u32Val2);
        return -1;
    }
    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[u32channel];
    if ((!pIspChDatas) || (pIspChDatas->_bIspChnEn == 0))
    {
        if ((IspLogGetEn() & 2) == 0)
        {
            return -1;
        }
        u32Val2 = 0xffc;
        goto next;
    }
    if (u32Node == 2)
    {
        *pu32width = pIspChDatas->_stIspCfgAttr.tCrop.w;
        stMSU32 = pIspChDatas->_stIspCfgAttr.tCrop.h;
    }
    else
    {
        if (u32Node == 1)
        {
            *pu32width = pIspChDatas->_stIspCfgAttr.tCrop.w;
            *pu32height = pIspChDatas->_stIspCfgAttr.tCrop.h;
            stISPDATAPRECISION = pIspChDatas->_stIspCfgAttr.eIspDataPrecision;
            goto next2;
        }
        *pu32width = (u32)pIspChDatas->_stIspCfgAttr.u16IQWidth;
        stMSU32 = (MS_U32)pIspChDatas->_stIspCfgAttr.u16IQHeight;
    }
    *pu32height = stMSU32;
    stISPDATAPRECISION = ISP_DATAPRECISION_16;
next2:
    *pu32PixelDepth = stISPDATAPRECISION;
    return 0;
}

static u16 _LIBCAMERA_IspMidReadResolutionId(void)
{
    return HalIspReadResolutionId();
}

static void _LIBCAMERA_IspMidReadChipInfo(void)
{
    CamOsDramInfo(&g_stChipInfo.tDramInfo);
    g_stChipInfo.u32ChipId = CamOsChipId();
    g_stChipInfo.u32ChipRevision = CamOsChipRevision();
    g_stChipInfo.u16ResolutionId = _LIBCAMERA_IspMidReadResolutionId();
}

int LIBCAMERA_CameraIspApplyLastDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u32 nIqGroup)
{
    u8 uVar1;
    MS_BOOL MVar2;
    u32 uVar3;
    int iVar4;
    DrvIspHandle_t *handle;
    u32 u32gain_p0_pre;
    u32 uVar5;
    u32 uVar6;
    u32 u32gain_p0;
    u32 u32gain_p1;
    u32 u32gain_post;

    if ((pIspChData == NULL) || (pIspChData->_bIspChnEn == 0))
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1f) < 0)
            CamOsPrintf("\0013%s channel %u not exist\n","LIBCAMERA_CameraIspApplyLastDGain",nSerialCh);
    LAB_60028c52:
        iVar4 = -1;
    }
    else
    {
        if (pIspChData->IqNE0.dummy2 != 0xdb)
        {
            uVar5 = pIspChData->_uIspIqActIndex;
            handle = DRV_ISP_GetHandle(pIspChData->_uIspDevId);
            if (handle == NULL)
                goto LAB_60028c52;
            pIspChData->nIspApplyDgainResult = 0;
            pIspChData->u32ApplyDGainCnt = pIspChData->u32ApplyDGainCnt + 1;
            uVar6 = pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.isp_gain_p0;
            u32gain_p1 = pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.isp_gain_p1;
            u32gain_post = pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.isp_gain_post;
            uVar1 = LIBCAMERA_IspMidIsPost3dnr(pIspChData->_eIspRunMode,pIspChData->stHdrCfg.eHDRMode);
            u32gain_p0_pre = 0;
            u32gain_p0 = uVar6;
            if (uVar1 == 0)
            {
                u32gain_p0 = 0;
                u32gain_p0_pre = uVar6;
            }
            MVar2 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
            pIspChData->tIq[uVar5].tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = MVar2;
            DRV_ISP_ApplyDGain(handle,u32gain_p0_pre,u32gain_p0,u32gain_p1,u32gain_post,10);
        }
        iVar4 = 0;
    }
    return iVar4;
}

int LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversion(u32 nVifCh, CommonIspChData_t *pIspChData)
{
    MI_S32 (*p_Var1)(MI_U32,  SensorPlaneInfo_t *);
    u32 uVar2;
    int iVar3;
    SensorShutterInfo_t tSensorShortShutterInfo;
    ISP_AE_HDR_Linear_Conversion_Output_t tAeConversionOutput;
    ISP_AE_HDR_Linear_Conversion_Input_t tAeConversionInput;
    SensorPlaneInfo_t stSensorPlaneLongInfo;

    memset(&stSensorPlaneLongInfo,0,0x90);
    memset(&tSensorShortShutterInfo,0,0x10);
    memset(&tAeConversionInput,0,0x44);
    memset(&tAeConversionOutput,0,0x1c);
    if (pIspChData == NULL)
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1f))
            return -1;
        iVar3 = 0x3a4;
    }
    else
    {
        if (nVifCh < 0xd)
        {
            tAeConversionInput.FNx10 = (u32)pIspChData->tAe.tAeOutput.FNx10;
            tAeConversionInput.Shutter = pIspChData->tAe.tAeOutput.Shutter;
            tAeConversionInput.SensorGain = pIspChData->tAe.tAeOutput.SensorGain;
            tAeConversionInput.IspGain = pIspChData->tAe.tAeOutput.IspGain;
            tAeConversionInput.ShutterHDR = pIspChData->tAe.tAeOutput.ShutterHDR;
            tAeConversionInput.SensorGainHDR = pIspChData->tAe.tAeOutput.SensorGainHDR;
            tAeConversionInput.IspGainHDR = pIspChData->tAe.tAeOutput.IspGainHDR;
            LIBCAMERA_CameraIspAlgoGetAeHdrModeBySensorGainShutter(pIspChData->_stIspSnrInfo.nAEGainCtrlNum, pIspChData->_stIspSnrInfo.nAEShutterCtrlNum,(s8)pIspChData->_eIspRunMode, &tAeConversionInput.HDRMode);
            if (tAeConversionInput.HDRMode == 0)
            {
                g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn(nVifCh,&stSensorPlaneLongInfo);
                tAeConversionInput.MaxShortSensorGain = 0;
                tAeConversionInput.MinShortSensorGain = 0;
            }
            else
            {
                CamOsMemcpy(&tSensorShortShutterInfo,&pIspChData->_stIspSnrShutterInfo,0x10);
                p_Var1 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn;
                tAeConversionInput.MinShortSensorGain = pIspChData->_u32IspSnrMinGainInfo;
                tAeConversionInput.MaxShortSensorGain = pIspChData->_u32IspSnrMaxGainInfo;
                uVar2 = CameraIsp_GetVifHdrChOffset();
                (*p_Var1)(uVar2 + nVifCh,&stSensorPlaneLongInfo);
            }
            tAeConversionInput.HDRExpRatio = 0x2800;
            tAeConversionInput.MaxLongShutter = stSensorPlaneLongInfo.u32AEShutter_max / 1000;
            tAeConversionInput.MinLongShutter = stSensorPlaneLongInfo.u32AEShutter_min / 1000;
            tAeConversionInput.MaxShortShutter = tSensorShortShutterInfo.max / 1000;
            tAeConversionInput.MinShortShutter = tSensorShortShutterInfo.min / 1000;
            iVar3 = LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversionParam(&tAeConversionInput,&tAeConversionOutput);
            if ((g_nIspDbgSkipFuncFlag & 1) != 0 || iVar3 != 0)
                return 0;
            if (tAeConversionInput.HDRMode != 0)
            {
                g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetUs(nVifCh,tAeConversionOutput.ShutterHDR);
                g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetGain(nVifCh,tAeConversionOutput.SensorGainHDR) ;
                nVifCh = nVifCh + 1;
            }
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetUs(nVifCh,tAeConversionOutput.Shutter);
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetGain(nVifCh,tAeConversionOutput.SensorGain);
            return 0;
        }
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1f))
            return -1;
        iVar3 = 0x3aa;
    }
    CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversion",iVar3);
    return -1;
}

void LIBCAMERA_CameraIspAlgo3aIqInit(CommonIspChData_t *pIspChData)
{
    static const u32 s_au32Init[] = {1, 0, 0, 0, 0, 0x10, 0, 0, 0x10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xa, 0x2d, 0x3f, 0x47, 0x96, 0xc8, 0, 0};
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 uVar5;
    MI_S32 (*p_Var6)(MI_U32,  SensorPlaneInfo_t *);
    MS_BOOL MVar7;
    u8 uVar8;
    u32 uVar9;
    MS_U32 MVar10;
    MI_S32 MVar11;
    iq_handle_t *handle;
    IqCfgHandle pvVar12;
    u16 uVar13;
    u32 uVar14;
    u32 uVar15;
    u32 uVar16;
    MS_U32 MVar18;
    MS_U16 MVar19;
    SensorShutterInfo_t stShutterHdrLongInfo;
    SensorShutterInfo_t ShutterHdrShortInfo;
    IQDEBUG_t tTempInitIqDbg;
    AeInitParam_t tAeInit;
    SensorPlaneInfo_t stSensorPlaneHdrLongInfo;

    uVar16 = pIspChData->_uIspDevId;
    memset(&stSensorPlaneHdrLongInfo,0,0x90);
    memset(&stShutterHdrLongInfo,0,0x10);
    memset(&ShutterHdrShortInfo,0,0x10);
    memcpy(&tTempInitIqDbg,(void *)s_au32Init,0x98);
    if (pIspChData == NULL)
    {
        uVar9 = IspLogGetEn();
        if (-1 < (int)(uVar9 << 0x1e))
            return;
        CamOsPrintf("%s, ch data:NULL\n","LIBCAMERA_CameraIspAlgo3aIqInit");
        return;
    }
    MVar19 = (MS_U16)pIspChData->_u32IspSnrMinGainInfo;
    MVar18 = pIspChData->_u32IspSnrMaxGainInfo;
    MVar7 = COMMON_ISP_IsRgbIrType(pIspChData->_stIspCfgAttr.eSnrRgbIrId);
    tAeInit.FNx10 = 0x10;
    if (MVar7 == 0)
    {
        tAeInit.isp_gain_max = 0x3ffff;
    }
    else
        tAeInit.isp_gain_max = 0x3fff;
    uVar1 = pIspChData->_stIspCfgAttr.u16IQWidth;
    tAeInit.fps = pIspChData->_u32IspSnrFpsInfo;
    uVar2 = pIspChData->_stIspCfgAttr.u16IQHeight;
    tAeInit.isp_gain = 0x400;
    uVar3 = pIspChData->tAwb.tAwbOutput.tGain.nRgain;
    tAeInit.Size = 0x6c;
    uVar4 = pIspChData->tAwb.tAwbOutput.tGain.nGbgain;
    tAeInit.sensor_gain = 0x400;
    tAeInit.sensor_id[0] = 0;
    uVar13 = pIspChData->tAwb.tAwbOutput.tGain.nBgain;
    tAeInit.shutter = 300;
    MVar10 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
    MVar7 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
    if (MVar7 == 0)
    {
        CamOsMemcpy(&stShutterHdrLongInfo,&pIspChData->_stIspSnrShutterInfo,0x10);
        tAeInit.sensor_gainHDRShort_min = 0;
        tAeInit.sensor_gainHDRShort_max = 0;
    }
    else
    {
        MVar7 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
        if (MVar7 == 0)
        {
            tAeInit.sensor_gainHDRShort_min = 0;
            tAeInit.sensor_gainHDRShort_max = 0;
            MVar18 = 0;
            MVar19 = 0;
        }
        else
        {
            CamOsMemcpy(&ShutterHdrShortInfo,&pIspChData->_stIspSnrShutterInfo,0x10);
            p_Var6 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn;
            uVar9 = CameraIsp_GetVifHdrChOffset();
            MVar11 = (*p_Var6)(uVar9 + MVar10,&stSensorPlaneHdrLongInfo);
            if (MVar11 != 0)
                return;
            stShutterHdrLongInfo.min = stSensorPlaneHdrLongInfo.u32AEShutter_min;
            stShutterHdrLongInfo.max = stSensorPlaneHdrLongInfo.u32AEShutter_max;
            stShutterHdrLongInfo.step = stSensorPlaneHdrLongInfo.u32AEShutter_step;
            tAeInit.sensor_gainHDRShort_max = MVar18;
            MVar18 = stSensorPlaneHdrLongInfo.u32AEGain_max;
            tAeInit.sensor_gainHDRShort_min = MVar19;
            MVar19 = (MS_U16)stSensorPlaneHdrLongInfo.u32AEGain_min;
        }
    }
    tAeInit.shutter_min = (MS_U16)(stShutterHdrLongInfo.min / 1000);
    tAeInit.shutterHDRShort_min = (MS_U16)(ShutterHdrShortInfo.min / 1000);
    tAeInit.shutter_max = stShutterHdrLongInfo.max / 1000;
    tAeInit.shutterHDRShort_max = ShutterHdrShortInfo.max / 1000;
    tAeInit.shutter_step = stShutterHdrLongInfo.step;
    tAeInit.shutterHDRShort_step = ShutterHdrShortInfo.step;
    tAeInit.sensor_gain_min = MVar19;
    tAeInit.sensor_gain_max = MVar18;
    MVar7 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
    if (MVar7 != 0)
    {
        MVar7 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
        if (MVar7 != 0)
            MVar10 = MVar10 + 1;
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUs(MVar10,&tAeInit.shutter);
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetGain(MVar10,&tAeInit.sensor_gain);
    }
    pIspChData->tAe.tAeDbg.AE_DEBUG_ENABLE_AE = 1;
    pIspChData->tAe.tAeDbg.AE_DEBUG_LEVEL = 0;
    g_stIspAlgoInputHnd[uVar16].ae.tAEDebug = &pIspChData->tAe.tAeDbg;
    g_stIspAlgoInputHnd[uVar16].ae.AvgBlkX = (u32)pIspChData->_stIspCfgAttr.tAeWin.u2BlkNum_x;
    uVar5 = pIspChData->_stIspCfgAttr.tAeWin.u2BlkNum_y;
    pIspChData->tAwb.tAwbDbg.AWB_DEBUG_LEVEL = 0;
    pIspChData->tAwb.tAwbDbg.AWB_DEBUG_AWB_ENABLE = 1;
    g_stIspAlgoInputHnd[uVar16].ae.AvgBlkY = (u32)uVar5;
    *(u16 *)((int)&pIspChData->tAe.tAeOutput.HdrRatio + 2) = 0;
    pIspChData->tAe.tAeOutput.FNx10 = 0x10;
    *(u16 *)((int)&pIspChData->tAe.tAeOutput.HdrRatio1 + 2) = 0;
    pIspChData->tAe.tAeOutput.CurYx10 = 100;
    *(u16 *)&pIspChData->tAe.tAeOutput.HdrRatio = 0x4000;
    *(u16 *)&pIspChData->tAe.tAeOutput.HdrRatio1 = 0x4000;
    g_stIspAlgoInputHnd[uVar16].awb.tAWBDebug = &pIspChData->tAwb.tAwbDbg;
    if (((uVar3 - 0x400U < 0x1c00) && (uVar4 - 0x400U < 0x1c00)) && (uVar13 - 0x400U < 0x1c00))
    {
        g_stIspAlgoInputHnd[uVar16].awb.InitRgain = uVar3;
        g_stIspAlgoInputHnd[uVar16].awb.InitGgain = uVar4;
    }
    else
    {
        g_stIspAlgoInputHnd[uVar16].awb.InitRgain = 0x400;
        g_stIspAlgoInputHnd[uVar16].awb.InitGgain = 0x400;
        uVar13 = 0x400;
    }
    g_stIspAlgoInputHnd[uVar16].awb.InitBgain = uVar13;
    pIspChData->_uIspIqActIndex = 0;
    CamOsMemcpy(&pIspChData->tIq[0].tIqDbg,&tTempInitIqDbg,0x98);
    g_stIspAlgoInputHnd[uVar16].iq.nSize = 0xa8;
    g_stIspAlgoInputHnd[uVar16].iq.nFrameCount = 0;
    g_stIspAlgoInputHnd[uVar16].iq.nBV = pIspChData->tAe.tAeOutput.i4BVx16384;
    g_stIspAlgoInputHnd[uVar16].iq.nIspGain = pIspChData->tAe.tAeOutput.IspGain;
    MVar18 = pIspChData->tAe.tAeOutput.IspGainHDR;
    g_stIspAlgoInputHnd[uVar16].iq.nChipTemp = 0x24;
    g_stIspAlgoInputHnd[uVar16].iq.nSensorTemp = 0x24;
    g_stIspAlgoInputHnd[uVar16].iq.tAvgs = NULL;
    g_stIspAlgoInputHnd[uVar16].iq.nIspGainHDR = MVar18;
    g_stIspAlgoInputHnd[uVar16].iq.nColorTemp = 0x16a8;
    g_stIspAlgoInputHnd[uVar16].iq.nAwbRx1024 = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nTotalGain = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nAwbGx1024 = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nAwbBx1024 = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nCropSizeW = (u32)uVar1;
    g_stIspAlgoInputHnd[uVar16].iq.nWdrRatiox1024 = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nIrindex = 0;
    g_stIspAlgoInputHnd[uVar16].iq.nCurHDRRatio[1] = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nCropSizeH = (u32)uVar2;
    g_stIspAlgoInputHnd[uVar16].iq.nAvgBlkX = 0x10;
    g_stIspAlgoInputHnd[uVar16].iq.nAvgBlkY = 0x10;
    g_stIspAlgoInputHnd[uVar16].iq.nDegree = 0;
    g_stIspAlgoInputHnd[uVar16].iq.nGMBlendRatio = 0x200;
    g_stIspAlgoInputHnd[uVar16].iq.nPreHDRRatio[0] = 0x4000;
    g_stIspAlgoInputHnd[uVar16].iq.nPreHDRRatio[1] = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nCurHDRRatio[0] = 0x4000;
    g_stIspAlgoInputHnd[uVar16].iq.tIQDebug = &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqDbg;
    g_stIspAlgoInputHnd[uVar16].iq.pHdrStats = NULL;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCMUpdate = MS_FALSE;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[0] = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[4] = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[8] = 0x400;
    g_stIspAlgoInputHnd[uVar16].iq.pNE0 = &pIspChData->IqNE0;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[1] = 0;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[2] = 0;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[3] = 0;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[5] = 0;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[6] = 0;
    g_stIspAlgoInputHnd[uVar16].iq.nMultiLS_CaliCCM[7] = 0;
    g_stIspAlgoInputHnd[uVar16].iq.pDefog = &pIspChData->Defog;
    g_stIspAlgoInputHnd[uVar16].iq.pHDRDyn = &pIspChData->stIspIqHdr;
    MVar7 = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid,pIspChData);
    if ((MVar7 == 0) || (-1 < (int)(pIspChData->_uIspCtrlFlag << 0x1e)))
    {
        MVar7 = COMMON_ISP_IsRgbIrType(pIspChData->_stIspCfgAttr.eSnrRgbIrId);
        if (MVar7 == 0)
        {
            MVar7 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
            if (MVar7 == 0)
            {
                uVar8 = LIBCAMERA_IspMidIsHdrType(pIspChData->stHdrCfg.eHDRMode);
                if (uVar8 == 0)
                {
                    g_stIspAlgoInputHnd[uVar16].iq.nMode = IQ_MODE_NORMAL;
                    goto LAB_6002e156;
                }
                uVar15 = 2;
            }
            else
            {
                uVar15 = 1;
            }
        }
        else
        {
            uVar15 = 3;
        }
        g_stIspAlgoInputHnd[uVar16].iq.nMode = uVar15;
    }
    else
        g_stIspAlgoInputHnd[uVar16].iq.nMode = IQ_MODE_YUV;
LAB_6002e156:
    uVar14 = pIspChData->_uIspIqActIndex;
    handle = pIspChData->tIq[uVar14].hIq;
    if (handle == NULL)
    {
        pvVar12 = IqInit(pIspChData->_pIsp3aCfgBufHnd,&g_stIspAlgoInputHnd[uVar16].iq, &pIspChData->tIq[uVar14].tIqOutput);
        pIspChData->tIq[uVar14].hIq = pvVar12;
    }
    else
    {
        handle->IqInput = &g_stIspAlgoInputHnd[uVar16].iq;
        hal_IQ_InitParameters(handle);
    }
}

void LIBCAMERA_CameraIspAlgo3aIqDeInit(CommonIspChData_t *pIspChData)
{
    u32 uVar1;
    u32 uVar2;

    if (pIspChData == NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch data:NULL\n","LIBCAMERA_CameraIspAlgo3aIqDeInit");
            return;
        }
    }
    else
    {
        pIspChData->_uIspIqActIndex = 0;
        pIspChData->_uIspIqPerFrameActIndex = 0;
        IqRelease(pIspChData->tIq[0].hIq);
        uVar2 = pIspChData->_uIspIqActIndex;
        pIspChData->tIq[uVar2].hIq = (IqCfgHandle)0x0;
        while (uVar2 + 1 < 3)
        {
            pIspChData->tIq[uVar2 + 1].hIq = (IqCfgHandle)0x0;
            uVar2 = uVar2 + 1;
        }
    }
}

void LIBCAMERA_CameraIspAlgoDoIq(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats)
{
    u16 uVar1;
    u16 uVar2;
    s64 lVar3;
    MS_BOOL MVar4;
    u8 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar9;
    ISPAESample_t *pIVar10;
    u32 uVar11;

    if (pIspChData == NULL)
    {
        uVar6 = IspLogGetEn();
        if (-1 < (int)(uVar6 << 0x1e))
            return;
        CamOsPrintf("%s, ch data:NULL\n","LIBCAMERA_CameraIspAlgoDoIq");
        return;
    }
    uVar9 = pIspChData->_uIspDevId;
    uVar11 = pIspChData->_uIspIqActIndex;
    if (((((0x1fff < pIspChData->tAwb.tAwbOutput.tGain.nRgain) || (0x1fff < pIspChData->tAwb.tAwbOutput.tGain.nGrgain)) || (0x1fff < pIspChData->tAwb.tAwbOutput.tGain.nGbgain)) || (0x1fff < pIspChData->tAwb.tAwbOutput.tGain.nBgain)) && (uVar6 = IspLogGetEn(), (int)(uVar6 << 0x1f) < 0))
        CamOsPrintf("[%s] Gain out of range\n","LIBCAMERA_CameraIspAlgoDoIq");
    CamOsMemset(&pIspChData->tIq[uVar11].tIqOutput.tIsp.Shd.wbg,0,0x2c);
    MVar4 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
    pIspChData->tIq[uVar11].tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = MVar4;
    pIspChData->tIq[uVar11].tIqOutput.tIsp.Shd.wbg.r_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nRgain;
    pIspChData->tIq[uVar11].tIqOutput.tIsp.Shd.wbg.gr_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGrgain;
    pIspChData->tIq[uVar11].tIqOutput.tIsp.Shd.wbg.gb_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGbgain;
    pIspChData->tIq[uVar11].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nBgain;
    g_stIspAlgoInputHnd[uVar9].iq.nSize = 0xa8;
    g_stIspAlgoInputHnd[uVar9].iq.nFrameCount = (MS_U32)pIspChData->_u64IspFrameCount;
    g_stIspAlgoInputHnd[uVar9].iq.n1stFrame = (pIspChData->_u32IspPipeAction & 0x1f) >> 4;
    g_stIspAlgoInputHnd[uVar9].iq.nBV = pIspChData->tAe.tAeOutput.i4BVx16384;
    g_stIspAlgoInputHnd[uVar9].iq.nGMBlendRatio = pIspChData->tAe.tAeOutput.GMBlendRatio;
    g_stIspAlgoInputHnd[uVar9].iq.nCurHDRRatio[0] = pIspChData->tAe.tAeOutput.HdrRatio;
    g_stIspAlgoInputHnd[uVar9].iq.nCurHDRRatio[1] = pIspChData->tAe.tAeOutput.HdrRatio1;
    g_stIspAlgoInputHnd[uVar9].iq.nFrameCount = (MS_U32)pIspChData->_u64IspFrameCount;
    lVar3 = (u64)pIspChData->tAe.tAeOutput.IspGain * (u64)pIspChData->tAe.tAeOutput.SensorGain + 0x200;
    g_stIspAlgoInputHnd[uVar9].iq.nTotalGain = (u32)lVar3 >> 10 | (int)((u64)lVar3 >> 0x20) << 0x16;
    g_stIspAlgoInputHnd[uVar9].iq.nIspGain = pIspChData->tAe.tAeOutput.IspGain;
    g_stIspAlgoInputHnd[uVar9].iq.nIspGainHDR = pIspChData->tAe.tAeOutput.IspGainHDR;
    g_stIspAlgoInputHnd[uVar9].iq.nShutter = pIspChData->tAe.tAeOutput.Shutter;
    g_stIspAlgoInputHnd[uVar9].iq.nChipTemp = 0x24;
    g_stIspAlgoInputHnd[uVar9].iq.nSensorTemp = 0x24;
    uVar1 = pIspChData->_stIspCfgAttr.u16IQWidth;
    g_stIspAlgoInputHnd[uVar9].iq.nColorTemp = (u32)pIspChData->tAwb.tAwbOutput.nColorTmp;
    g_stIspAlgoInputHnd[uVar9].iq.nAwbRx1024 = (u32)pIspChData->tAwb.tAwbOutput.tGain.nRgain;
    g_stIspAlgoInputHnd[uVar9].iq.nAwbGx1024 = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGrgain;
    uVar2 = pIspChData->tAwb.tAwbOutput.tGain.nBgain;
    g_stIspAlgoInputHnd[uVar9].iq.nCropSizeW = (u32)uVar1;
    uVar1 = pIspChData->_stIspCfgAttr.u16IQHeight;
    g_stIspAlgoInputHnd[uVar9].iq.nAwbBx1024 = (u32)uVar2;
    g_stIspAlgoInputHnd[uVar9].iq.nWdrRatiox1024 = 0x400;
    g_stIspAlgoInputHnd[uVar9].iq.nIrindex = 0;
    g_stIspAlgoInputHnd[uVar9].iq.nCropSizeH = (u32)uVar1;
    g_stIspAlgoInputHnd[uVar9].iq.nDegree = 0;
    g_stIspAlgoInputHnd[uVar9].iq.nAvgBlkX = 0x10;
    g_stIspAlgoInputHnd[uVar9].iq.nAvgBlkY = 0x10;
    pIVar10 = NULL;
    if (ptStats != NULL)
        pIVar10 = ptStats->pAE0;
    g_stIspAlgoInputHnd[uVar9].iq.tAvgs = pIVar10;
    g_stIspAlgoInputHnd[uVar9].iq.pHdrStats = NULL;
    MVar4 = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid,pIspChData);
    if ((MVar4 == 0) || (-1 < (int)(pIspChData->_uIspCtrlFlag << 0x1e)))
    {
        MVar4 = COMMON_ISP_IsRgbIrType(pIspChData->_stIspCfgAttr.eSnrRgbIrId);
        if (MVar4 == 0)
        {
            MVar4 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
            if (MVar4 == 0)
            {
                uVar5 = LIBCAMERA_IspMidIsHdrType(pIspChData->stHdrCfg.eHDRMode);
                if (uVar5 == 0)
                {
                    g_stIspAlgoInputHnd[uVar9].iq.nMode = IQ_MODE_NORMAL;
                    goto LAB_6002911e;
                }
                uVar7 = 2;
            }
            else
            {
                uVar7 = 1;
            }
        }
        else
        {
            uVar7 = 3;
        }
        g_stIspAlgoInputHnd[uVar9].iq.nMode = uVar7;
    }
    else
        g_stIspAlgoInputHnd[uVar9].iq.nMode = IQ_MODE_YUV;
LAB_6002911e:
    g_stIspAlgoInputHnd[uVar9].iq.tIQDebug = &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqDbg;
    g_stIspAlgoInputHnd[uVar9].iq.pNE0 = &pIspChData->IqNE0;
    g_stIspAlgoInputHnd[uVar9].iq.pHDRDyn = &pIspChData->stIspIqHdr;
    uVar6 = pIspChData->_uIspCtrlFlag;
    g_stIspAlgoInputHnd[uVar9].iq.pDefog = &pIspChData->Defog;
    if ((uVar6 & 3) != 0)
        DoIq(pIspChData->tIq[uVar11].hIq,&g_stIspAlgoInputHnd[uVar9].iq, &pIspChData->tIq[uVar11].tIqOutput);
    g_stIspAlgoInputHnd[uVar9].iq.nPreHDRRatio[0] = pIspChData->tAe.tAeOutput.HdrRatio;
    g_stIspAlgoInputHnd[uVar9].iq.nPreHDRRatio[1] = pIspChData->tAe.tAeOutput.HdrRatio1;
}

void LIBCAMERA_CameraIspAlgoDoIqPerFrame(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats)
{
    u16 uVar1;
    s64 lVar2;
    MS_BOOL MVar3;
    u8 uVar4;
    u32 uVar5;
    int iVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    ISPAESample_t *pIVar11;
    u32 uVar12;
    IqCfgHandle pvVar13;
    u32 uVar14;

    if (pIspChData == NULL)
    {
        uVar5 = IspLogGetEn();
        if (-1 < (int)(uVar5 << 0x1e))
            return;
        CamOsPrintf("%s, ch data:NULL\n","LIBCAMERA_CameraIspAlgoDoIqPerFrame");
        return;
    }
    uVar10 = pIspChData->_uIspDevId;
    uVar12 = pIspChData->_uIspIqActIndex;
    if (((((0x1fff < pIspChData->tAwb.tAwbOutput.tGain.nRgain) || (0x1fff < pIspChData->tAwb.tAwbOutput.tGain.nGrgain)) || (0x1fff < pIspChData->tAwb.tAwbOutput.tGain.nGbgain)) || (0x1fff < pIspChData->tAwb.tAwbOutput.tGain.nBgain)) && (uVar5 = IspLogGetEn(), (int)(uVar5 << 0x1f) < 0))
        CamOsPrintf("[%s] Gain out of range\n","LIBCAMERA_CameraIspAlgoDoIqPerFrame");
    pvVar13 = pIspChData->tIq[uVar12].hIq;
    CamOsMemset(&pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg,0,0x2c);
    MVar3 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
    pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = MVar3;
    if (*(int *)((int)pvVar13 + 0x67348) == 0)
    {
        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.r_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nRgain;
        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.gr_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGrgain;
        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.gb_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGbgain;
        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nBgain;
    }
    else
    {
        iVar6 = *(int *)((int)pvVar13 + 0x67354);
        uVar14 = (u32)*(u16 *)((int)pvVar13 + 0x6734c);
        uVar9 = (u32)*(u16 *)((int)pvVar13 + 0x6734e);
        uVar7 = (u32)*(u16 *)((int)pvVar13 + 0x67350);
        uVar5 = (u32)*(u16 *)((int)pvVar13 + 0x67352);
        if (((0x7fffff < iVar6 * uVar14) || (0x7fffff < iVar6 * uVar9)) || ((0x7fffff < iVar6 * uVar7 || (0x7fffff < iVar6 * uVar5))))
        {
            if (uVar9 < uVar14)
                uVar9 = uVar14;
            if (uVar9 < uVar7)
                uVar9 = uVar7;
            if (uVar5 < uVar9)
                uVar5 = uVar9;
            iVar6 = ((int)(0x7ffc00) / (int)(uVar5));
        }
        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.r_gain = iVar6 * uVar14 >> 10;
        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.gr_gain = iVar6 * (u32)*(u16 *)((int)pvVar13 + 0x6734e) >> 10;
        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.gb_gain = iVar6 * (u32)*(u16 *)((int)pvVar13 + 0x67350) >> 10;
        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)*(u16 *)((int)pvVar13 + 0x67352) * iVar6 >> 10;
    }
    g_stIspAlgoInputHnd[uVar10].iq.nSize = 0xa8;
    g_stIspAlgoInputHnd[uVar10].iq.nBV = pIspChData->tAe.tAeOutput.i4BVx16384;
    g_stIspAlgoInputHnd[uVar10].iq.nGMBlendRatio = pIspChData->tAe.tAeOutput.GMBlendRatio;
    g_stIspAlgoInputHnd[uVar10].iq.nCurHDRRatio[0] = pIspChData->tAe.tAeOutput.HdrRatio;
    g_stIspAlgoInputHnd[uVar10].iq.nCurHDRRatio[1] = pIspChData->tAe.tAeOutput.HdrRatio1;
    g_stIspAlgoInputHnd[uVar10].iq.nFrameCount = (MS_U32)pIspChData->_u64IspFrameCount;
    g_stIspAlgoInputHnd[uVar10].iq.n1stFrame = (pIspChData->_u32IspPipeAction & 0x1f) >> 4;
    lVar2 = (u64)pIspChData->tAe.tAeOutput.IspGain * (u64)pIspChData->tAe.tAeOutput.SensorGain + 0x200;
    g_stIspAlgoInputHnd[uVar10].iq.nTotalGain = (u32)lVar2 >> 10 | (int)((u64)lVar2 >> 0x20) << 0x16;
    g_stIspAlgoInputHnd[uVar10].iq.nIspGain = pIspChData->tAe.tAeOutput.IspGain;
    g_stIspAlgoInputHnd[uVar10].iq.nIspGainHDR = pIspChData->tAe.tAeOutput.IspGainHDR;
    g_stIspAlgoInputHnd[uVar10].iq.nShutter = pIspChData->tAe.tAeOutput.Shutter;
    g_stIspAlgoInputHnd[uVar10].iq.nChipTemp = 0x24;
    g_stIspAlgoInputHnd[uVar10].iq.nSensorTemp = 0x24;
    g_stIspAlgoInputHnd[uVar10].iq.nColorTemp = (u32)pIspChData->tAwb.tAwbOutput.nColorTmp;
    g_stIspAlgoInputHnd[uVar10].iq.nAwbRx1024 = (u32)pIspChData->tAwb.tAwbOutput.tGain.nRgain;
    g_stIspAlgoInputHnd[uVar10].iq.nAwbGx1024 = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGrgain;
    g_stIspAlgoInputHnd[uVar10].iq.nAwbBx1024 = (u32)pIspChData->tAwb.tAwbOutput.tGain.nBgain;
    g_stIspAlgoInputHnd[uVar10].iq.nWdrRatiox1024 = 0x400;
    g_stIspAlgoInputHnd[uVar10].iq.nIrindex = 0;
    uVar1 = pIspChData->_stIspCfgAttr.u16IQWidth;
    g_stIspAlgoInputHnd[uVar10].iq.nDegree = 0;
    g_stIspAlgoInputHnd[uVar10].iq.nCropSizeW = (u32)uVar1;
    g_stIspAlgoInputHnd[uVar10].iq.nCropSizeH = (u32)pIspChData->_stIspCfgAttr.u16IQHeight;
    g_stIspAlgoInputHnd[uVar10].iq.nAvgBlkX = 0x10;
    g_stIspAlgoInputHnd[uVar10].iq.nAvgBlkY = 0x10;
    pIVar11 = NULL;
    if (ptStats != NULL)
        pIVar11 = ptStats->pAE0;
    g_stIspAlgoInputHnd[uVar10].iq.tAvgs = pIVar11;
    g_stIspAlgoInputHnd[uVar10].iq.pHdrStats = NULL;
    MVar3 = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid,pIspChData);
    if ((MVar3 == 0) || (-1 < (int)(pIspChData->_uIspCtrlFlag << 0x1e)))
    {
        MVar3 = COMMON_ISP_IsRgbIrType(pIspChData->_stIspCfgAttr.eSnrRgbIrId);
        if (MVar3 == 0)
        {
            MVar3 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
            if (MVar3 == 0)
            {
                uVar4 = LIBCAMERA_IspMidIsHdrType(pIspChData->stHdrCfg.eHDRMode);
                if (uVar4 == 0)
                {
                    g_stIspAlgoInputHnd[uVar10].iq.nMode = IQ_MODE_NORMAL;
                    goto LAB_60029422;
                }
                uVar8 = 2;
            }
            else
            {
                uVar8 = 1;
            }
        }
        else
        {
            uVar8 = 3;
        }
        g_stIspAlgoInputHnd[uVar10].iq.nMode = uVar8;
    }
    else
        g_stIspAlgoInputHnd[uVar10].iq.nMode = IQ_MODE_YUV;
LAB_60029422:
    g_stIspAlgoInputHnd[uVar10].iq.tIQDebug = &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqDbg;
    g_stIspAlgoInputHnd[uVar10].iq.pNE0 = &pIspChData->IqNE0;
    g_stIspAlgoInputHnd[uVar10].iq.pHDRDyn = &pIspChData->stIspIqHdr;
    uVar5 = pIspChData->_uIspCtrlFlag;
    g_stIspAlgoInputHnd[uVar10].iq.pDefog = &pIspChData->Defog;
    if ((uVar5 & 3) != 0)
        DoIqPerFrame(pIspChData->tIq[uVar12].hIq,&g_stIspAlgoInputHnd[uVar10].iq, &pIspChData->tIq[uVar12].tIqOutput);
    g_stIspAlgoInputHnd[uVar10].iq.nPreHDRRatio[0] = pIspChData->tAe.tAeOutput.HdrRatio;
    g_stIspAlgoInputHnd[uVar10].iq.nPreHDRRatio[1] = pIspChData->tAe.tAeOutput.HdrRatio1;
}

void LIBCAMERA_IspWqApplyDGain(void *pParam, u32 nIqGroup)
{
    u8 uVar1;
    DrvIspHandle_t *handle;
    u32 uVar2;
    CommonIspChData_t *pCVar3;
    u32 u32GainP0;
    u32 u32GainP1;
    u32 u32GainPost;

    uVar2 = *(u32 *)pParam;
    handle = DRV_ISP_GetHandle(uVar2);
    if (((handle != NULL) && (pCVar3 = g_stCommonIspDev[uVar2]._pIspChDatas[*(int *)((int)pParam + 4)], pCVar3 != NULL)) && (pCVar3->_bIspChnEn != 0))
    {
        uVar2 = 0;
        pCVar3->nIspApplyDgainResult = 0;
        pCVar3->u32ApplyDGainCnt = pCVar3->u32ApplyDGainCnt + 1;
        CamOsMemcpy(&u32GainP0,(void *)((int)pParam + 0x38),4);
        CamOsMemcpy(&u32GainP1,(void *)((int)pParam + 0x3c),4);
        CamOsMemcpy(&u32GainPost,(void *)((int)pParam + 0x40),4);
        uVar1 = LIBCAMERA_IspMidIsPost3dnr(pCVar3->_eIspRunMode,pCVar3->stHdrCfg.eHDRMode);
        if (uVar1 == 0)
        {
            uVar2 = u32GainP0;
            u32GainP0 = 0;
        }
        DRV_ISP_ApplyDGain(handle,uVar2,u32GainP0,u32GainP1,u32GainPost,10);
    }
    return;
}

void LIBCAMERA_IspWqApplyAwbGain(void *pParam, u32 nIqGroup)
{
    MS_BOOL MVar1;
    DrvIspHandle_t *handle;
    CommonIspChData_t *pCVar2;
    u32 nDevId;

    nDevId = *(u32 *)pParam;
    handle = DRV_ISP_GetHandle(nDevId);
    if (((handle != NULL) && (pCVar2 = g_stCommonIspDev[nDevId]._pIspChDatas[*(int *)((int)pParam + 4)], pCVar2 != NULL)) && (pCVar2->_bIspChnEn != 0))
    {
        MVar1 = COMMON_ISP_IsEnableHdrPipe(pCVar2->_eIspRunMode);
        *(MS_BOOL *)((int)pParam + 0x34) = MVar1;
        DRV_ISP_ApplyAwbGain(handle,(IqWbgCfg_t *)((int)pParam + 0xc),10);
        return;
    }
}

IspMidWorkResult_e LIBCAMERA_IspWqAddAwbGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup)
{
    u8 bVar1;
    u32 uVar2;
    IspMidWorkResult_e IVar3;
    IspMidWorkParam_t tIspMidWorkParam;

    if ((pIspChData == NULL) || (pIspChData->_bIspChnEn == 0))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("\0013%s channel %u not exist\n","LIBCAMERA_IspWqAddAwbGain",nSerialCh);
        IVar3 = ISPMID_WORK_FAIL;
    }
    else if (pIspChData->IqNE0.dummy2 == 0xdb)
    {
        IVar3 = ISPMID_WORK_OK;
    }
    else
    {
        bVar1 = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
        tIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
        tIspMidWorkParam.SensorParam_t.uGain = nCameraShadowGroup;
        tIspMidWorkParam.SensorParam_t.uCH = nSerialCh;
        CamOsMemcpy(&tIspMidWorkParam.SensorParam_t.uShutter, &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tIsp.Shd.wbg,0x2c);
        IVar3 = IspMidWorkAdd(&pIspChData->_stIspIqWQ,uFrameID + u32Dgain_Frm_Cnt_Diff, LIBCAMERA_IspWqApplyAwbGain,ISPMID_WORK_PARAM_TYPE_3A,&tIspMidWorkParam, "AwbGain",(u32)bVar1 | u32Dgain_Frm_Cnt_Diff << 0x10);
    }
    return IVar3;
}

void IspMidWqApplyHdrRatio(void *pParam, u32 nIqGroup)
{
    MS_BOOL MVar1;
    u32 uVar2;
    DrvIspHandle_t *handle;
    int v1;
    CommonIspChData_t *pCVar3;

    if ((pParam == NULL) || (3 < *(u32 *)((int)pParam + 4)))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            v1 = 0xab8;
        LAB_600283e8:
            CamOsPrintf("%s, line:%d error!\n","IspMidWqApplyHdrRatio",v1);
            return;
        }
    }
    else
    {
        pCVar3 = g_stCommonIspDev[*(u32 *)pParam]._pIspChDatas[*(u32 *)((int)pParam + 4)];
        if ((pCVar3 == NULL) || (pCVar3->_bIspChnEn == 0))
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
            {
                v1 = 0xabf;
                goto LAB_600283e8;
            }
        }
        else
        {
            handle = DRV_ISP_GetHandle(*(u32 *)pParam);
            if ((handle != NULL) && (MVar1 = COMMON_ISP_IsEnableHdrPipe(pCVar3->_eIspRunMode), MVar1 != 0))
            {
                DrvIspApplyHdrRatio(handle,*(u32 *)((int)pParam + 0x30));
                return;
            }
        }
    }
}

void LIBCAMERA_AddHdrRatioWorkQueue(u32 nSerialCh, CommonIspChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff)
{
    MS_BOOL MVar1;
    u8 bVar2;
    u32 uVar3;
    int v1;
    IspMidWorkParam_t tIspMidWorkParam;

    memset(&tIspMidWorkParam,0,0x50);
    if (nSerialCh < 4)
    {
        if ((pChData != NULL) && (pChData->_bIspChnEn != 0))
        {
            MVar1 = COMMON_ISP_IsEnableHdrPipe(pChData->_eIspRunMode);
            if (MVar1 != 0)
            {
                tIspMidWorkParam.SensorParam_t.nDevId = pChData->_uIspDevId;
                tIspMidWorkParam.AeOutputParam_t.HdrRatio = pChData->tAe.tAeOutput.HdrRatio;
                tIspMidWorkParam.AeOutputParam_t.HdrRatio1 = pChData->tAe.tAeOutput.HdrRatio1;
                tIspMidWorkParam.SensorParam_t.uCH = nSerialCh;
                bVar2 = LIBCAMERA_IspMidIsFrameMode(pChData->_eIspRunMode);
                IspMidWorkAdd(&pChData->_stIspIqWQ,uFrameID + u32Dgain_Frm_Cnt_Diff,IspMidWqApplyHdrRatio, ISPMID_WORK_PARAM_TYPE_DGAIN,&tIspMidWorkParam,"HdrRatio", (u32)bVar2 | u32Dgain_Frm_Cnt_Diff << 0x10);
            }
            goto LAB_60029942;
        }
        uVar3 = IspLogGetEn();
        if (-1 < (int)(uVar3 << 0x1e))
            goto LAB_60029942;
        v1 = 0xad9;
    }
    else
    {
        uVar3 = IspLogGetEn();
        if (-1 < (int)(uVar3 << 0x1e))
            goto LAB_60029942;
        v1 = 0xad3;
    }
    CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_AddHdrRatioWorkQueue",v1);
    LAB_60029942:;
}

int LIBCAMERA_CameraIspRawFetchConfig(u32 nDevId, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    ss_miu_addr_t *psVar1;
    ss_miu_addr_t nAddr;
    ss_miu_addr_t nAddr_00;
    ss_miu_addr_t raw_addr;
    ss_miu_addr_t sVar2;
    DrvIspHandle_t *handle;
    int iVar3;
    u32 uVar4;
    MS_BOOL bEn;
    u32 uVar5;
    MI_BOOL bVar6;
    u32 nRawFetchCh;
    EXTRDMA_PATH eExtRdmaPath;
    IspRdmaCfg_t tIspRawFetchCfg;

    handle = DRV_ISP_GetHandle(nDevId);
    nRawFetchCh = 0;
    memset(&tIspRawFetchCfg,0,0x4c);
    eExtRdmaPath = ISP_RDMA_SEG_DISABLE;
    if ((handle == NULL) || (ptRawFetchCfg == NULL))
        return -1;
    CamOsMemset(&tIspRawFetchCfg,0,0x4c);
    iVar3 = LIBCAMERA_CameraIspRawFetchGetPathByNode(eRawFetchNode,&nRawFetchCh,&eExtRdmaPath);
    if (iVar3 == -1)
        return -1;
    tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
    switch (ptRawFetchCfg->ePixelFmt)
    {
        case eCameraPixelFmtDomain_Bayer8BPP:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_8;
            goto LAB_60029dea;
        case eCameraPixelFmtDomain_Bayer10BPP:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_10;
            goto LAB_60029dea;
        case eCameraPixelFmtDomain_Bayer12BPP:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_12;
            break;
        case eCameraPixelFmtDomain_YUYV:
        case eCameraPixelFmtDomain_NV12:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
            if (ptRawFetchCfg->tY2bCfg.bY2bEnable != 0)
                goto LAB_60029dea;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_YUV;
            goto LAB_60029dec;
        case eCameraPixelFmtDomain_BayerFbc12:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
            break;
        case eCameraPixelFmtDomain_Bayer16BPP_Mode2:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16_MODE2;
            break;
        case eCameraPixelFmtDomain_ARGB8888:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_ARGB8888;
            goto LAB_60029e58;
        case eCameraPixelFmtDomain_RGB101010:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_ARGB101010;
        LAB_60029e58:
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_YUV;
            goto LAB_60029dec;
        default:
            break;
    }
LAB_60029dea:
    tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
LAB_60029dec:
    DRV_ISP_ModulePrepare(handle,E_ISP_MODULE_RDMA,(void *)nRawFetchCh);
    if (eExtRdmaPath != ISP_RDMA_SEG_DISABLE)
        goto LAB_60029e28;
    if (((ptRawFetchCfg->nIsRawFetchRingMode == 0) || (ptRawFetchCfg->nIsRawFetchAutoMode == 0)) || (1 < tIspRawFetchCfg.eIspDataPrecision - ISP_DATAPRECISION_10))
    {
        if (tIspRawFetchCfg.eIspDataPrecision == ISP_DATAPRECISION_FBC_12)
            goto LAB_60029e10;
        bEn = 0;
    }
    else
    {
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
    LAB_60029e10:
        DRV_ISP_DMA_DmaFbdFrameWidth(handle,nRawFetchCh,ptRawFetchCfg->nWidth - ptRawFetchCfg->nStartX);
        bEn = 1;
    }
    DRV_ISP_DMA_DmaFbdEnable(handle,nRawFetchCh,bEn);
LAB_60029e28:
    switch (ptRawFetchCfg->eBayerID)
    {
        case eCamerBayerID_RG:
        case eCameraRGBIRID_R0:
            tIspRawFetchCfg.eBayerId = BAYER_RG;
            break;
        case eCamerBayerID_GR:
            tIspRawFetchCfg.eBayerId = BAYER_GR;
            break;
        case eCamerBayerID_BG:
            tIspRawFetchCfg.eBayerId = BAYER_BG;
            break;
        default:
            tIspRawFetchCfg.eBayerId = BAYER_GB;
    }
    tIspRawFetchCfg.eYuvOrder = (YUV_ORDER)((ptRawFetchCfg->eYuvOrder & ~E_CAMERA_YUV422_YVYU) == E_CAMERA_YUV422_YUYV);
    tIspRawFetchCfg.tPipeExtCfg.nWdmaGenVsyncLineToRdma = 4;
    bVar6 = ptRawFetchCfg->eHdrType == eCameraHDRType_VC;
    tIspRawFetchCfg.tPipeExtCfg.nRdmaAutoTriggerModeSelect = (u32)bVar6;
    tIspRawFetchCfg.tPipeExtCfg.nRdmaVsyncFromLineOrExt = (u32)!bVar6;
    if (ptRawFetchCfg->tY2bCfg.bY2bEnable != 0)
    {
        tIspRawFetchCfg.tY2bCfg.bY2bEnable = ptRawFetchCfg->tY2bCfg.bY2bEnable;
        tIspRawFetchCfg.tY2bCfg.bDiEnable = ptRawFetchCfg->tY2bCfg.bDiEnable;
        tIspRawFetchCfg.tY2bCfg.bSwapYC = ptRawFetchCfg->tY2bCfg.bSwapYC;
        tIspRawFetchCfg.tY2bCfg.bSwapUV = ptRawFetchCfg->tY2bCfg.bSwapUV;
        tIspRawFetchCfg.tY2bCfg.eMode = ptRawFetchCfg->tY2bCfg.eMode;
    }
    tIspRawFetchCfg.eCompressMode = ptRawFetchCfg->eCompressMode;
    if (tIspRawFetchCfg.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_CE_6;
    }
    else if (tIspRawFetchCfg.eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_48;
    tIspRawFetchCfg.eCrcMode = ptRawFetchCfg->eCrcMode;
    DRV_ISP_RdmaGetMiuReqParam(ptRawFetchCfg->nWidth,ptRawFetchCfg->nHeight,&tIspRawFetchCfg.u8MiuReqThrd, &tIspRawFetchCfg.u8MiuReqMax);
    if (((ptRawFetchCfg->nPitch != 0) && (ptRawFetchCfg->nWidth != 0)) && (ptRawFetchCfg->nHeight != 0))
    {
        tIspRawFetchCfg.u32StartX = ptRawFetchCfg->nStartX;
        tIspRawFetchCfg.nIsHeadTail = 1;
        tIspRawFetchCfg.nIsRawFetchAutoMode = ptRawFetchCfg->nIsRawFetchAutoMode;
        tIspRawFetchCfg.nIsRawFetchRingMode = ptRawFetchCfg->nIsRawFetchRingMode;
        tIspRawFetchCfg.u32Width = ptRawFetchCfg->nWidth;
        tIspRawFetchCfg.u32Height = ptRawFetchCfg->nHeight;
        tIspRawFetchCfg.u32Pitch = ptRawFetchCfg->nPitch;
        iVar3 = DRV_ISP_DMA_IsSegExtDma();
        if ((iVar3 == 0) || (eExtRdmaPath == ISP_RDMA_SEG_DISABLE))
        {
            DRV_ISP_DMA_RawFetchPipeConfig(handle,nRawFetchCh,&tIspRawFetchCfg);
        }
        else
        {
            DRV_ISP_DMA_SegExtRdmaConfig(handle,eExtRdmaPath,&tIspRawFetchCfg);
            DRV_ISP_DMA_SegExtRdmaRawFetchBaseAddr(handle,eExtRdmaPath,ptRawFetchCfg->nPhysAddr);
        }
    }
    uVar5 = nRawFetchCh;
    psVar1 = &ptRawFetchCfg->nPhysAddr;
    sVar2 = *psVar1;
    iVar3 = *(int *)((int)&ptRawFetchCfg->nPhysAddr + 4);
    raw_addr = *psVar1;
    nAddr_00 = *psVar1;
    nAddr = *psVar1;
    if (((u32)sVar2 != 0 || iVar3 != 0) && (eExtRdmaPath == ISP_RDMA_SEG_DISABLE))
    {
        uVar4 = LIBCAMERA_MODULE_GetMiuSelBoundry();
        DRV_ISP_DMA_RdmaMiuSel(handle,uVar5,(u16)(iVar3 != 0 || uVar4 <= (u32)sVar2));
        if (ptRawFetchCfg->nIsRawFetchRingMode == 0)
        {
            DRV_ISP_DMA_RdmaSetFrameIndexMode(handle,nRawFetchCh,0);
            DRV_ISP_DMA_DmaFetchRingBufferEnable(handle,nRawFetchCh,0);
            DRV_ISP_DMA_RawFetchPipeUpdateAddr(handle,nRawFetchCh,raw_addr);
        }
        else
        {
            DRV_ISP_DMA_RdmaSetFrameIndexMode(handle,nRawFetchCh,1);
            if (ptRawFetchCfg->nHeight == 0)
            {
                uVar5 = g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nHeight;
            }
            else
                uVar5 = g_stCommonIspDev[nDevId].u32IspHdrRingHeight;
            DRV_ISP_DMA_DmaFetchSetRingBufferSize(handle,nRawFetchCh,uVar5 - 1);
            DRV_ISP_DMA_DmaFetchRingBufferEnable(handle,nRawFetchCh,1);
            DRV_ISP_DMA_RdmaUpdateBaseAddrEx(handle,nRawFetchCh,nAddr,0);
            DRV_ISP_DMA_RdmaUpdateBaseAddrEx(handle,nRawFetchCh,nAddr_00,1);
        }
        DRV_ISP_DMA_RawFetchPipeEnable(handle,nRawFetchCh);
    }
    DRV_ISP_ModuleConfirm(handle,E_ISP_MODULE_RDMA,(void *)nRawFetchCh);
    return 0;
}

int LIBCAMERA_CameraIspRawStoreConfig(u32 nDevId, CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    ss_miu_addr_t *psVar1;
    ss_miu_addr_t nAddr;
    ss_miu_addr_t nAddr_00;
    ss_miu_addr_t raw_addr;
    ss_miu_addr_t sVar2;
    DrvIspHandle_t *handle;
    MS_BOOL bEn;
    u32 uVar3;
    u32 uVar4;
    void *pData;
    int iVar5;
    IspWdmaCfg_t tIspRawStoreCfg;

    handle = DRV_ISP_GetHandle(nDevId);
    memset(&tIspRawStoreCfg,0,0x18);
    if ((handle == NULL) || (ptRawStoreCfg == NULL))
    {
    LAB_6002a384:
        return -1;
    }
    switch (eRawStoreNode)
    {
        case eRawStoreNode_P0HEAD:
        case eRawStoreNode_P1HEAD:
            tIspRawStoreCfg.nIsHeadTail = 1;
            pData = (void *)eRawStoreNode;
            break;
        case eRawStoreNode_P0TAIL:
            pData = NULL;
            break;
        case eRawStoreNode_P1TAIL:
            pData = (void *)0x1;
            break;
        default:
            goto LAB_6002a384;
        case eRawStoreNode_WDMA_PIPE:
            tIspRawStoreCfg.nIsHeadTail = 1;
            pData = (void *)ptRawStoreCfg->nWdmaPipeId;
    }
    switch (ptRawStoreCfg->ePixelFmt)
    {
        case eCameraPixelFmtDomain_Bayer8BPP:
            uVar4 = 0;
            break;
        case eCameraPixelFmtDomain_Bayer10BPP:
            uVar4 = 1;
            break;
        case eCameraPixelFmtDomain_Bayer12BPP:
            uVar4 = 2;
            break;
        default:
            uVar4 = 4;
            break;
        case eCameraPixelFmtDomain_BayerFbc12:
            uVar4 = 10;
    }
    ptRawStoreCfg->eIspDataPrecision = uVar4;
    DRV_ISP_ModulePrepare(handle,E_ISP_MODULE_WDMA,pData);
    if (((ptRawStoreCfg->nIsRawStoreRingMode == 0) || (ptRawStoreCfg->nIsRawStoreAutoMode == 0)) || (1 < ptRawStoreCfg->eIspDataPrecision - 1U))
    {
        if (ptRawStoreCfg->eIspDataPrecision != 10)
        {
            bEn = 0;
            goto LAB_6002a262;
        }
    }
    else
        ptRawStoreCfg->eIspDataPrecision = 10;
    bEn = 1;
LAB_6002a262:
    DRV_ISP_DMA_DmaFbcEnable(handle,(u32)pData,bEn);
    DRV_ISP_WdmaGetMiuReqParam((u16)eRawStoreNode,(u16)ptRawStoreCfg->nIsRawStoreRingMode, (u16)ptRawStoreCfg->nIsRawStoreAutoMode,&tIspRawStoreCfg.u8MiuReqThrd, &tIspRawStoreCfg.u8MiuReqMax);
    if (((ptRawStoreCfg->nPitch[0] != 0) && (ptRawStoreCfg->nWidth != 0)) && (ptRawStoreCfg->nHeight != 0))
    {
        tIspRawStoreCfg.eIspDataPrecision = ptRawStoreCfg->eIspDataPrecision;
        tIspRawStoreCfg.nIsRawStoreAutoMode = ptRawStoreCfg->nIsRawStoreAutoMode;
        tIspRawStoreCfg.u32Width = ptRawStoreCfg->nWidth;
        tIspRawStoreCfg.u32Height = ptRawStoreCfg->nHeight;
        DRV_ISP_DMA_RawStorePipeConfig(handle,(u32)pData,&tIspRawStoreCfg);
    }
    psVar1 = ptRawStoreCfg->nPhysAddr;
    sVar2 = *psVar1;
    iVar5 = *(int *)((int)ptRawStoreCfg->nPhysAddr + 4);
    raw_addr = *psVar1;
    nAddr_00 = *psVar1;
    nAddr = *psVar1;
    if ((u32)sVar2 != 0 || iVar5 != 0)
    {
        uVar4 = LIBCAMERA_MODULE_GetMiuSelBoundry();
        DRV_ISP_DMA_WdmaMiuSel(handle,(u32)pData,(u16)(iVar5 != 0 || uVar4 <= (u32)sVar2));
        if (ptRawStoreCfg->nIsRawStoreRingMode == 0)
        {
            DRV_ISP_DMA_WdmaSetFrameIndexMode(handle,(u32)pData,0);
            DRV_ISP_DMA_DmaRingBufferEnable(handle,(u32)pData,0);
            DRV_ISP_DMA_RawStorePipeUpdateAddr(handle,(u32)pData,raw_addr);
        }
        else
        {
            DRV_ISP_DMA_WdmaSetFrameIndexMode(handle,(u32)pData,1);
            if (ptRawStoreCfg->nHeight == 0)
            {
                uVar3 = g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nHeight;
            }
            else
                uVar3 = g_stCommonIspDev[nDevId].u32IspHdrRingHeight;
            DRV_ISP_DMA_DmaSetRingBufferSize(handle,(u32)pData,uVar3 - 1);
            DRV_ISP_DMA_DmaRingBufferEnable(handle,(u32)pData,1);
            DRV_ISP_DMA_WdmaUpdateBaseAddrEx(handle,(u32)pData,nAddr,0);
            DRV_ISP_DMA_WdmaUpdateBaseAddrEx(handle,(u32)pData,nAddr_00,1);
        }
        DRV_ISP_DMA_RawStorePipeEnable(handle,(u32)pData);
    }
    DRV_ISP_ModuleConfirm(handle,E_ISP_MODULE_WDMA,pData);
    return 0;
}

int LIBCAMERA_CameraIspRawStore(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    DRV_ISP_HANDLE hDrvIsp = DRV_ISP_GetHandle(nDevId);
    CommonIspChData_t *pIspChData;
    ISP_EXT_WDMA_ATTR tExtWdmaAttr;
    CameraRawFetchCfg_t tRawFetchCfg;
    u32 nVifCh;
    int nRet;

    if (nDevId != 0 || nSerialCh > 3)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("[%s, #%d] error!\n", "LIBCAMERA_CameraIspRawStore", 0xe6d);
        }
        return -1;
    }
    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
    if (!pIspChData || !pIspChData->_bIspChnEn)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("[%s, #%d] NULL!\n", "LIBCAMERA_CameraIspRawStore", 0xe75);
        }
        return -1;
    }
    nVifCh = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId) % 12;
    if (ptRawStoreCfg->u16CapHdrRawEnable & 0x8000)
    {
        g_mi_vif_internal_apis.DRV_VIF_COMMON_InputMaskFrameSync(nVifCh, 1, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        if (nVifCh != 11)
        {
            g_mi_vif_internal_apis.DRV_VIF_COMMON_InputMaskFrameSync(nVifCh + 1, 1, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        }
        g_mi_vif_internal_apis.DRV_VIF_COMMON_TriggerMaskChange(nVifCh);
        CamOsMsSleep(66);
        if (IspLogGetEn() & 1)
        {
            CamOsPrintf("~~~~~~ b: Vif(%d) Mask=[0x%x] Dis ~~~~~~\n", nVifCh, DRV_ISP_VifGetInputMask(hDrvIsp));
        }
        HalIspIrqResetIp(g_stDrvIspHnd[0].hHalIspHnd, 0x8000);
        COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, NULL, E_ISP_CMDQ_IF_CB_RIU);
        DRV_ISP_SetIspInputMask(hDrvIsp, 1, 1, 0, 0);
        DRV_ISP_SetIspInputMask(hDrvIsp, 0, 1, 0, 0);
        IspMidWorkFlush(&pIspChData->_stIspIqWQ);
        DRV_ISP_EnableHwRegShadow(hDrvIsp, 0, 0);
        switch (pIspChData->_stIspCfgAttr.eIspDataPrecision)
        {
            case ISP_DATAPRECISION_8:
                ptRawStoreCfg->ePixelFmt = eCameraPixelFmtDomain_Bayer8BPP;
                if (IspLogGetEn() & 8)
                    CamOsPrintf("\0014HDR 8-bits\n");
                break;
            case ISP_DATAPRECISION_10:
                ptRawStoreCfg->ePixelFmt = eCameraPixelFmtDomain_Bayer10BPP;
                if (IspLogGetEn() & 8)
                    CamOsPrintf("\0014HDR 10-bits\n");
                break;
            case ISP_DATAPRECISION_12:
                ptRawStoreCfg->ePixelFmt = eCameraPixelFmtDomain_Bayer12BPP;
                if (IspLogGetEn() & 8)
                    CamOsPrintf("\0014HDR 12-bits\n");
                break;
            case ISP_DATAPRECISION_16:
                ptRawStoreCfg->ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
                if (IspLogGetEn() & 8)
                    CamOsPrintf("\0014HDR 16-bits\n");
                break;
            case ISP_DATAPRECISION_FBC_12:
                ptRawStoreCfg->ePixelFmt = eCameraPixelFmtDomain_BayerFbc12;
                if (IspLogGetEn() & 8)
                    CamOsPrintf("\0014HDR FBC12\n");
                break;
            default:
                if (IspLogGetEn() & 2)
                    CamOsPrintf("[%s] data precision error!! fmt: %d\n", "LIBCAMERA_CameraIspRawStore",
                                pIspChData->_stIspCfgAttr.eIspDataPrecision);
                break;
        }
        ptRawStoreCfg->eIspDataPrecision = pIspChData->_stIspCfgAttr.eIspDataPrecision;
        ptRawStoreCfg->eBayerID = pIspChData->_stIspCfgAttr.eSnrBayerID;
        ptRawStoreCfg->nWidth = g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nWidth;
        ptRawStoreCfg->nHeight = g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nHeight;
        ptRawStoreCfg->nPitch[0] = g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nPitch;
        ptRawStoreCfg->nIsRawStoreAutoMode = 1;
        if ((ptRawStoreCfg->u16CapHdrRawEnable & 0x7fff) == 0)
        {
            ptRawStoreCfg->nPhysAddr[0] = g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nMiuAddr;
            ptRawStoreCfg->nIsRawStoreRingMode = g_stCommonIspDev[nDevId].u32IspHdrRingHeight != 0;
        }
        else
        {
            g_nIspDbgSkipFuncFlag |= 2;
            DRV_ISP_RegisterCallback(hDrvIsp, E_ISP_CB_TYPE_ISP_WDMA1_DONE, LIBCAMERA_CameraIspCaptureHdrRawWdmaDoneProc, pIspChData);
            pIspChData->nCapHdrPipeBufMiuAddr = ptRawStoreCfg->nPhysAddr[0];
            pIspChData->nIspImageStoreCounter = 0;
            pIspChData->nIspImageStoreRdmaCounter = 0;
            ptRawStoreCfg->nIsRawStoreRingMode = 0;
        }
    }
    if (eNode != eRawStoreNode_ISP1OUT)
    {
        pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
        if (!hDrvIsp || !pIspChData || !pIspChData->_bIspChnEn)
        {
            return -1;
        }
        switch (eNode)
        {
            case eRawStoreNode_P0HEAD:
            case eRawStoreNode_P1HEAD:
            case eRawStoreNode_WDMA_PIPE:
                if (eNode == eRawStoreNode_P0HEAD)
                {
                    if (ptRawStoreCfg->u16DmaEn == 0)
                    {
                        COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, NULL, E_ISP_CMDQ_IF_CB_RIU);
                        DRV_ISP_DMA_RawStorePipeDisable(hDrvIsp, 0);
                        DRV_ISP_RegisterCallback(DRV_ISP_GetHandle(nDevId), E_ISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
                        pIspChData->nIspImageStoreCounter = 0;
                        return 0;
                    }
                    pIspChData->nIspImageStoreCounter = 0;
                    DRV_ISP_RegisterCallback(DRV_ISP_GetHandle(nDevId), E_ISP_CB_TYPE_ISP_WDMA0_DONE,
                                             LIBCAMERA_CameraIspCaptureRawWdmaDoneProc, pIspChData);
                }
                if (IspLogGetEn() & 1)
                {
                    CamOsPrintf("ISP %d WDMA: W=%u , H=%u, Pitch=%u, Fmt=%d, BufAddr=0x%llX, Ring=%u\n", eNode, ptRawStoreCfg->nWidth,
                                ptRawStoreCfg->nHeight, ptRawStoreCfg->nPitch[0], ptRawStoreCfg->ePixelFmt, ptRawStoreCfg->nPhysAddr[0],
                                ptRawStoreCfg->nIsRawStoreRingMode);
                }
                nRet = LIBCAMERA_CameraIspRawStoreConfig(nDevId, eNode, ptRawStoreCfg);
                if (ptRawStoreCfg->u16CapHdrRawEnable & 0x8000)
                {
                    if ((ptRawStoreCfg->u16CapHdrRawEnable & 0x7fff) == 0)
                    {
                        memset(&tRawFetchCfg, 0, sizeof(tRawFetchCfg));
                        tRawFetchCfg.u16CapHdrRawEnable = 0x8000;
                        LIBCAMERA_CameraIspRawFetch(nDevId, nSerialCh, eRawFetchNode_P1HEAD, &tRawFetchCfg);
                        LIBCAMERA_IspMidMaskIspInput(nDevId, pIspChData->_eIspRunMode, 0, 0);
                        g_nIspDbgSkipFuncFlag &= ~2;
                    }
                    else
                    {
                        DRV_ISP_DMA_RawFetchPipeDisable(hDrvIsp, 1);
                    }
                    DRV_ISP_EnableHwRegShadow(hDrvIsp, 0, 1);
                    COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, g_stCommonIspDev[pIspChData->_uIspDevId]._pstIspLocalCmdqHnd,
                                                 E_ISP_CMDQ_IF_CB_BUF);
                    if (IspLogGetEn() & 1)
                    {
                        CamOsPrintf("~~~~~~ a: Vif(%d) Mask=[0x%x] En ~~~~~~\n", nVifCh, DRV_ISP_VifGetInputMask(hDrvIsp));
                    }
                    g_mi_vif_internal_apis.DRV_VIF_COMMON_InputMaskFrameSync(nVifCh, 0, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
                    if (nVifCh != 11)
                    {
                        g_mi_vif_internal_apis.DRV_VIF_COMMON_InputMaskFrameSync(nVifCh + 1, 0, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
                    }
                    g_mi_vif_internal_apis.DRV_VIF_COMMON_TriggerMaskChange(nVifCh);
                }
                return nRet;
            case eRawStoreNode_EXT_DMA_PATH0:
                return 0;
            case eRawStoreNode_ISPOUT:
            case eRawStoreNode_RGBIR_IR_ONLY:
            case eRawStoreNode_ISPOUT_CROP:
            case eRawStoreNode_EXT_WDMA_HDROUT:
            case eRawStoreNode_EXT_WDMA_BF_3DNR:
            case eRawStoreNode_EXT_WDMA_BF_WDR:
            case eRawStoreNode_EXT_WDMA_BF_RGB2YUV:
                break;
            default:
                if (IspLogGetEn() & 2)
                {
                    CamOsPrintf("Camera raw store can't support this node. Node = %d\n", eNode);
                }
                return -1;
        }
    }

    CamOsMemset(&tExtWdmaAttr, 0, sizeof(tExtWdmaAttr));
    switch (ptRawStoreCfg->eYuvOrder)
    {
        case E_CAMERA_YUV422_YUYV:
            tExtWdmaAttr.bSwapYC = 0;
            tExtWdmaAttr.bSwapUV = 0;
            break;
        case E_CAMERA_YUV422_UYVY:
            tExtWdmaAttr.bSwapYC = 1;
            tExtWdmaAttr.bSwapUV = 0;
            break;
        case E_CAMERA_YUV422_YVYU:
            tExtWdmaAttr.bSwapYC = 0;
            tExtWdmaAttr.bSwapUV = 1;
            break;
        case E_CAMERA_YUV422_VYUY:
            tExtWdmaAttr.bSwapYC = 1;
            tExtWdmaAttr.bSwapUV = 1;
            break;
        default:
            break;
    }
    tExtWdmaAttr.x = 0;
    tExtWdmaAttr.y = 0;
    if (eNode == eRawStoreNode_RGBIR_IR_ONLY)
    {
        tExtWdmaAttr.height = ptRawStoreCfg->nHeight >> 1;
        tExtWdmaAttr.width = ptRawStoreCfg->nWidth >> 1;
    }
    else
    {
        tExtWdmaAttr.width = ptRawStoreCfg->nWidth;
        tExtWdmaAttr.height = ptRawStoreCfg->nHeight;
    }
    tExtWdmaAttr.nExtWdmaMiuAddr[0] = ptRawStoreCfg->nPhysAddr[0];
    tExtWdmaAttr.nExtWdmaMiuAddr[1] = ptRawStoreCfg->nPhysAddr[1];
    tExtWdmaAttr.nExtWdmaMiuAddr[2] = ptRawStoreCfg->nPhysAddr[2];
    tExtWdmaAttr.nExtWdmaMiuPitch[0] = ptRawStoreCfg->nPitch[0];
    tExtWdmaAttr.nExtWdmaMiuPitch[1] = ptRawStoreCfg->nPitch[1];
    tExtWdmaAttr.nExtWdmaMiuPitch[2] = ptRawStoreCfg->nPitch[2];
    tExtWdmaAttr.u16DmaEn = ptRawStoreCfg->u16DmaEn;
    tExtWdmaAttr.eExtWdmaFmtDomainMode = (ISP_EXT_WDMA_FMT_DOMAIN_MODE)ptRawStoreCfg->eExtWdmaFmtDomainMode;
    tExtWdmaAttr.u16CropEn = ptRawStoreCfg->u16CropEn;
    tExtWdmaAttr.bStoreAutoMode = ptRawStoreCfg->nIsRawStoreAutoMode;
    if (tExtWdmaAttr.u16CropEn != 0 &&
        (ptRawStoreCfg->tExtWdmaCrop.width != ptRawStoreCfg->nWidth || ptRawStoreCfg->tExtWdmaCrop.height != ptRawStoreCfg->nHeight))
    {
        if (IspLogGetEn() & 1)
        {
            CamOsPrintf("[DMA420]Crop W/H(%u, %u) should be equal to WDMA W/H(%u, %u))\n", ptRawStoreCfg->tExtWdmaCrop.width,
                        ptRawStoreCfg->tExtWdmaCrop.height, ptRawStoreCfg->nWidth, ptRawStoreCfg->nHeight);
        }
        ptRawStoreCfg->tExtWdmaCrop.width = ptRawStoreCfg->nWidth;
        ptRawStoreCfg->tExtWdmaCrop.height = ptRawStoreCfg->nHeight;
    }
    tExtWdmaAttr.eCompressMode = ptRawStoreCfg->eCompressMode;
    tExtWdmaAttr.eCrcMode = ptRawStoreCfg->eCrcMode;
    tExtWdmaAttr.u32FrameIdx = ptRawStoreCfg->u32FrameIdx;
    tExtWdmaAttr.eWdmaType = (ISP_Ext_WDMA_Type_e)ptRawStoreCfg->eWdmaType;
    CamOsMemcpy(&tExtWdmaAttr.tExtWdmaCrop, &ptRawStoreCfg->tExtWdmaCrop, sizeof(tExtWdmaAttr.tExtWdmaCrop));

    switch (eNode)
    {
        case eRawStoreNode_RGBIR_IR_ONLY:
            tExtWdmaAttr.eExtWdmaPath = ISP_WDMA_RGBIR_IN;
            break;
        case eRawStoreNode_EXT_WDMA_HDROUT:
            break;
        case eRawStoreNode_EXT_WDMA_BF_3DNR:
        case eRawStoreNode_EXT_WDMA_BF_WDR:
        case eRawStoreNode_EXT_WDMA_BF_RGB2YUV:
            tExtWdmaAttr.eExtWdmaPath = (WDMA_PATH)eNode;
            break;
        default:
            tExtWdmaAttr.eExtWdmaPath = ISP_WDMA_ISP_OUT;
            break;
    }

    if (DRV_ISP_DMA_IsExtWdma420() && eNode == eRawStoreNode_ISPOUT)
    {
        DRV_ISP_RegisterCallback(hDrvIsp, E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, LIBCAMERA_CameraIspImageStoreLineCntHitProc, pIspChData);
        DRV_ISP_ModulePrepare(hDrvIsp, E_ISP_MODULE_DMA420, NULL);
    }
    else if (eNode == eRawStoreNode_RGBIR_IR_ONLY)
    {
        DRV_ISP_ModulePrepare(hDrvIsp, E_ISP_MODULE_WDMA, (void *)HalIspRgbIrDmaGetId());
        DRV_ISP_ModulePrepare(hDrvIsp, E_ISP_MODULE_DMA420, NULL);
    }
    else if (eNode == eRawStoreNode_ISP1OUT)
    {
        tExtWdmaAttr.bIsIsp1 = 1;
    }

    nRet = DRV_ISP_DMA_ExtWdmaActConfig(hDrvIsp, tExtWdmaAttr);

    if (DRV_ISP_DMA_IsExtWdma420() && eNode == eRawStoreNode_ISPOUT)
    {
        DRV_ISP_ModuleConfirm(hDrvIsp, E_ISP_MODULE_DMA420, NULL);
    }
    else if (eNode == eRawStoreNode_RGBIR_IR_ONLY)
    {
        DRV_ISP_ModuleConfirm(hDrvIsp, E_ISP_MODULE_WDMA, (void *)HalIspRgbIrDmaGetId());
        DRV_ISP_ModuleConfirm(hDrvIsp, E_ISP_MODULE_DMA420, NULL);
    }
    return nRet;
}

int LIBCAMERA_CameraIspCaptureHdrPipeRawImage(u32 u32nChannel, u32 u32Enable, u32 u32PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth)
{
    MS_BOOL MVar1;
    u8 uVar2;
    DrvIspHandle_t *handle;
    u32 uVar3;
    char *pcVar4;
    MS_U32 MVar5;
    int iVar6;
    u32 uVar7;
    CommonIspChData_t *pData;
    u64 uVar8;
    CameraRawFetchCfg_t tRawFetchCfg;
    CameraRawStoreCfg_t tRawStoreCfg;

    handle = DRV_ISP_GetHandle(0);
    if (3 < u32nChannel)
    {
        uVar3 = IspLogGetEn();
        if (-1 < (int)(uVar3 << 0x1e))
            return -1;
        uVar7 = 0x10b5;
        pcVar4 = "[%s, #%d] error!\n";
    LAB_6002aabc:
        CamOsPrintf(pcVar4,"LIBCAMERA_CameraIspCaptureHdrPipeRawImage",uVar7);
        return -1;
    }
    pData = g_stCommonIspDev[0]._pIspChDatas[u32nChannel];
    if (((pData == NULL) || (pData->_bIspChnEn == 0)) || (MVar1 = COMMON_ISP_IsEnableHdrPipe(pData->_eIspRunMode), MVar1 == 0))
    {
        uVar3 = IspLogGetEn();
        if (-1 < (int)(uVar3 << 0x1e))
            return -1;
        uVar7 = 0x10bd;
        pcVar4 = "%s, line:%d error!\n";
        goto LAB_6002aabc;
    }
    if (((pData->_stIspCfgAttr.tCrop.w != u32Width) || (pData->_stIspCfgAttr.tCrop.h != u32Height) ) || (pData->_stIspCfgAttr.eIspDataPrecision != u32PixelDepth))
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
            CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_CameraIspCaptureHdrPipeRawImage",0x10c3);
        uVar3 = IspLogGetEn();
        if (-1 < (int)(uVar3 << 0x1e))
            return -1;
        CamOsPrintf("Input (w,h,d)=(%d,%d,%d), Ch (w,h,d)=(%d,%d,%d)\n",u32Width,u32Height,u32PixelDepth ,pData->_stIspCfgAttr.tCrop.w,pData->_stIspCfgAttr.tCrop.h, pData->_stIspCfgAttr.eIspDataPrecision);
        return -1;
    }
    uVar2 = LIBCAMERA_IspMidIsFrameMode(pData->_eIspRunMode);
    if (uVar2 != 0)
        return 0;
    if (u32Enable != 0)
    {
        MVar5 = COMMON_ISP_GetVifChBySensorId(pData->_uIspSensorBindId);
        uVar8 = (((u64)((u32)(MVar5) % (u32)(0xc)) << 32) | ((u32)(MVar5) / (u32)(0xc)));
        iVar6 = (int)(uVar8 >> 0x20);
        g_nIspDbgSkipFuncFlag = g_nIspDbgSkipFuncFlag | 2;
        DRV_ISP_VifSetInputMask(g_stDrvIspHnd + pData->_uIspDevId,0,1);
        CamOsMsSleep(0x42);
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1f) < 0)
        {
            uVar3 = DRV_ISP_VifGetInputMask(handle);
            CamOsPrintf("~~~~~~ b: Vif(%d) Mask=[0x%x] En ~~~~~~\n",iVar6,uVar3);
        }
        HalIspIrqResetIp(g_stDrvIspHnd[0].hHalIspHnd,0x8000);
        COMMON_ISP_CmdqPreSwitchMode(pData->_uIspDevId,g_stCommonIspDev[pData->_uIspDevId]._pstIspLocalCmdqHnd, E_ISP_CMDQ_IF_CB_RIU);
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pData->_uIspDevId,E_ISP_MODULE_WDMA,(void *)0x1);
        DRV_ISP_SetIspInputMask(handle,1,1,0,0);
        DRV_ISP_SetIspInputMask(handle,0,1,0,0);
        IspMidWorkFlush(&pData->_stIspIqWQ);
        DRV_ISP_EnableHwRegShadow(handle,0,0);
        DRV_ISP_RegisterCallback(handle,E_ISP_CB_TYPE_ISP_WDMA1_DONE,LIBCAMERA_CameraIspCaptureHdrRawWdmaDoneProc, pData);
        pData->nIspImageStoreCounter = 0;
        *(u32 *)&pData->nCapHdrPipeBufMiuAddr = u32PhysicalAddress;
        *(u32 *)((int)&pData->nCapHdrPipeBufMiuAddr + 4) = 0;
        pData->nIspImageStoreRdmaCounter = 0;
        CamOsMemset(&tRawStoreCfg,0,0x80);
        switch (pData->_stIspCfgAttr.eIspDataPrecision)
        {
            case ISP_DATAPRECISION_8:
                tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer8BPP;
                uVar3 = IspLogGetEn();
                if (-1 < (int)(uVar3 << 0x1c))
                    goto LAB_6002aca4;
                pcVar4 = "\0014HDR 8-bits\n";
                break;
            case ISP_DATAPRECISION_10:
                tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer10BPP;
                uVar3 = IspLogGetEn();
                if (-1 < (int)(uVar3 << 0x1c))
                    goto LAB_6002aca4;
                pcVar4 = "\0014HDR 10-bits\n";
                break;
            case ISP_DATAPRECISION_12:
                tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer12BPP;
                uVar3 = IspLogGetEn();
                if (-1 < (int)(uVar3 << 0x1c))
                    goto LAB_6002aca4;
                pcVar4 = "\0014HDR 12-bits\n";
                break;
            default:
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                    CamOsPrintf("[%s] data precision error!! fmt: %d\n", "LIBCAMERA_CameraIspCaptureHdrPipeRawImage", pData->_stIspCfgAttr.eIspDataPrecision);
                goto LAB_6002aca4;
            case ISP_DATAPRECISION_16:
                tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
                uVar3 = IspLogGetEn();
                if (-1 < (int)(uVar3 << 0x1c))
                    goto LAB_6002aca4;
                pcVar4 = "\0014HDR 16-bits\n";
                break;
            case ISP_DATAPRECISION_FBC_12:
                tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_BayerFbc12;
                uVar3 = IspLogGetEn();
                if (-1 < (int)(uVar3 << 0x1c))
                    goto LAB_6002aca4;
                pcVar4 = "\0014HDR FBC12\n";
        }
        CamOsPrintf(pcVar4);
    LAB_6002aca4:
        tRawStoreCfg.eIspDataPrecision = pData->_stIspCfgAttr.eIspDataPrecision;
        tRawStoreCfg.eBayerID = pData->_stIspCfgAttr.eSnrBayerID;
        tRawStoreCfg.nWidth = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nWidth;
        tRawStoreCfg.nHeight = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nHeight;
        tRawStoreCfg.nPitch[0] = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nPitch;
        tRawStoreCfg.nPhysAddr[0] = pData->nCapHdrPipeBufMiuAddr;
        tRawStoreCfg.nIsRawStoreAutoMode = 1;
        tRawStoreCfg.nIsRawStoreRingMode = 0;
        LIBCAMERA_CameraIspRawStoreConfig(0,eRawStoreNode_P1HEAD,&tRawStoreCfg);
        DRV_ISP_DMA_RawFetchPitchAddrConfig(handle,1,g_stCommonIspDev[0].stIspHdrBufPoolInfo.nWidth, g_stCommonIspDev[0].stIspHdrBufPoolInfo.nHeight, pData->_stIspCfgAttr.eIspDataPrecision,pData->nCapHdrPipeBufMiuAddr,0,0, g_stCommonIspDev[0].stIspHdrBufPoolInfo.nPitch,0);
        DRV_ISP_EnableHwRegShadow(handle,0,1);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pData->_uIspDevId,E_ISP_MODULE_WDMA,(void *)0x1);
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1f) < 0)
        {
            uVar3 = DRV_ISP_VifGetInputMask(handle);
            CamOsPrintf("~~~~~~ a: Vif(%d) Mask=[0x%x] En ~~~~~~\n",iVar6,uVar3);
        }
        DRV_ISP_VifSetInputMask(g_stDrvIspHnd + pData->_uIspDevId,0,0);
        return 0;
    }
    MVar5 = COMMON_ISP_GetVifChBySensorId(pData->_uIspSensorBindId);
    uVar8 = (((u64)((u32)(MVar5) % (u32)(0xc)) << 32) | ((u32)(MVar5) / (u32)(0xc)));
    iVar6 = (int)(uVar8 >> 0x20);
    DRV_ISP_VifSetInputMask(g_stDrvIspHnd + pData->_uIspDevId,0,1);
    CamOsMsSleep(0x42);
    uVar3 = IspLogGetEn();
    if ((int)(uVar3 << 0x1f) < 0)
    {
        uVar3 = DRV_ISP_VifGetInputMask(handle);
        CamOsPrintf("~~~~~~ b: Vif(%d) Mask=[0x%x] Dis ~~~~~~\n",iVar6,uVar3);
    }
    HalIspIrqResetIp(g_stDrvIspHnd[0].hHalIspHnd,0x8000);
    COMMON_ISP_CmdqPreSwitchMode(pData->_uIspDevId,g_stCommonIspDev[pData->_uIspDevId]._pstIspLocalCmdqHnd, E_ISP_CMDQ_IF_CB_RIU);
    DRV_ISP_ModulePrepare(g_stDrvIspHnd + pData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
    DRV_ISP_ModulePrepare(g_stDrvIspHnd + pData->_uIspDevId,E_ISP_MODULE_WDMA,(void *)0x1);
    DRV_ISP_EnableHwRegShadow(handle,0,0);
    DRV_ISP_SetIspInputMask(handle,1,1,0,0);
    DRV_ISP_SetIspInputMask(handle,0,1,0,0);
    IspMidWorkFlush(&pData->_stIspIqWQ);
    CamOsMemset(&tRawStoreCfg,0,0x80);
    switch (pData->_stIspCfgAttr.eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer8BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar4 = "\0014HDR 8-bits\n";
            LAB_6002ae8e:
                CamOsPrintf(pcVar4);
            }
            break;
        case ISP_DATAPRECISION_10:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer10BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar4 = "\0014HDR 10-bits\n";
                goto LAB_6002ae8e;
            }
            break;
        case ISP_DATAPRECISION_12:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer12BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar4 = "\0014HDR 12-bits\n";
                goto LAB_6002ae8e;
            }
            break;
        default:
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1e) < 0)
                CamOsPrintf("[%s] data precision error!! fmt: %d\n", "LIBCAMERA_CameraIspCaptureHdrPipeRawImage", pData->_stIspCfgAttr.eIspDataPrecision);
            break;
        case ISP_DATAPRECISION_16:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar4 = "\0014HDR 16-bits\n";
                goto LAB_6002ae8e;
            }
            break;
        case ISP_DATAPRECISION_FBC_12:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_BayerFbc12;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar4 = "\0014HDR FBC12\n";
                goto LAB_6002ae8e;
            }
    }
    tRawStoreCfg.eIspDataPrecision = pData->_stIspCfgAttr.eIspDataPrecision;
    tRawStoreCfg.eBayerID = pData->_stIspCfgAttr.eSnrBayerID;
    tRawStoreCfg.nIsRawStoreAutoMode = 1;
    tRawStoreCfg.nWidth = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nWidth;
    tRawStoreCfg.nHeight = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nHeight;
    tRawStoreCfg.nPitch[0] = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nPitch;
    tRawStoreCfg.nPhysAddr[0] = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nMiuAddr;
    tRawStoreCfg.nIsRawStoreRingMode = (u32)(g_stCommonIspDev[0].u32IspHdrRingHeight != 0);
    LIBCAMERA_CameraIspRawStoreConfig(0,eRawStoreNode_P1HEAD,&tRawStoreCfg);
    CamOsMemset(&tRawFetchCfg,0,0x48);
    switch (pData->_stIspCfgAttr.eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer8BPP;
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1c))
                goto LAB_6002af8e;
            pcVar4 = "\0014HDR 8-bits\n";
            break;
        case ISP_DATAPRECISION_10:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer10BPP;
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1c))
                goto LAB_6002af8e;
            pcVar4 = "\0014HDR 10-bits\n";
            break;
        case ISP_DATAPRECISION_12:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer12BPP;
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1c))
                goto LAB_6002af8e;
            pcVar4 = "\0014HDR 12-bits\n";
            break;
        default:
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1e) < 0)
                CamOsPrintf("[%s] data precision error!! fmt: %d\n", "LIBCAMERA_CameraIspCaptureHdrPipeRawImage", pData->_stIspCfgAttr.eIspDataPrecision);
            goto LAB_6002af8e;
        case ISP_DATAPRECISION_16:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1c))
                goto LAB_6002af8e;
            pcVar4 = "\0014HDR 16-bits\n";
            break;
        case ISP_DATAPRECISION_FBC_12:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_BayerFbc12;
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1c))
                goto LAB_6002af8e;
            pcVar4 = "\0014HDR FBC12\n";
    }
    CamOsPrintf(pcVar4);
LAB_6002af8e:
    tRawFetchCfg.eBayerID = pData->_stIspCfgAttr.eSnrBayerID;
    tRawFetchCfg.nStartX = 0;
    tRawFetchCfg.nWidth = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nWidth;
    tRawFetchCfg.nHeight = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nHeight;
    tRawFetchCfg.nPitch = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nPitch;
    tRawFetchCfg.nIsRawFetchAutoMode = 1;
    tRawFetchCfg.nIsRawFetchRingMode = 1;
    tRawFetchCfg.nPhysAddr = g_stCommonIspDev[0].stIspHdrBufPoolInfo.nMiuAddr;
    tRawFetchCfg.eHdrType = pData->stHdrCfg.eHDRMode;
    LIBCAMERA_CameraIspRawFetchConfig(0,eRawFetchNode_P1HEAD,&tRawFetchCfg);
    DRV_ISP_SetIspInputMask(handle,1,0,1,0);
    DRV_ISP_SetIspInputMask(handle,0,0,1,0);
    DRV_ISP_EnableHwRegShadow(handle,0,1);
    DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
    DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pData->_uIspDevId,E_ISP_MODULE_WDMA,(void *)0x1);
    uVar3 = IspLogGetEn();
    if ((int)(uVar3 << 0x1f) < 0)
    {
        uVar3 = DRV_ISP_VifGetInputMask(handle);
        CamOsPrintf("~~~~~~ a: Vif(%d) Mask=[0x%x] Dis ~~~~~~\n",iVar6,uVar3);
    }
    DRV_ISP_VifSetInputMask(g_stDrvIspHnd + pData->_uIspDevId,0,0);
    g_nIspDbgSkipFuncFlag = g_nIspDbgSkipFuncFlag & 0xfffffffd;
    return 0;
}

void LIBCAMERA_CameraIspCaptureHdrRawWdmaDoneProc(void *pData, void *pParam)
{
    MS_BOOL MVar1;
    u32 uVar2;
    DrvIspHandle_t *handle;
    u32 uVar3;
    u32 nDevId;
    CommonIspChData_t *pIspChData = pData;

    if ((((pIspChData != NULL) && (pIspChData->_bIspChnEn != 0)) && (MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode), MVar1 != 0)) && (pIspChData->_uIspDevId == 0))
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        nDevId = pIspChData->_uIspDevId;
        handle = DRV_ISP_GetHandle(nDevId);
        uVar3 = pIspChData->nIspImageStoreCounter;
        pIspChData->nIspImageStoreCounter = uVar3 + 1;
        if (uVar3 != 0)
            DRV_ISP_RegisterCallback(handle,E_ISP_CB_TYPE_ISP_WDMA1_DONE,(DrvIspCallback)0x0,NULL);
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("[%s] Done(%d)\n","LIBCAMERA_CameraIspCaptureHdrRawWdmaDoneProc", pIspChData->nIspImageStoreCounter);
        CamOsMutexUnlock(&g_stCommonIspDev[nDevId].stIspMutexLock);
        return;
    }
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1e) < 0)
    {
        CamOsPrintf("%s, line:%d error!\n","LIBCAMERA_CameraIspCaptureHdrRawWdmaDoneProc",0x11fa);
        return;
    }
}

int LIBCAMERA_CameraIspAlgoLoadIqFile(u32 nDevId, u32 nCh, void **hnd)
{
    u32 uVar1;
    int nIqSize;
    char *p0;
    u32 uVar2;
    u32 uVar3;
    int v0;
    u32 *v4;
    u64 p0_00;
    int local_30;
    int iStack_2c;

    if (hnd == NULL)
    {
        uVar1 = IspLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
            return -1;
        CamOsPrintf("[%s] invalid handle!\n","LIBCAMERA_CameraIspAlgoLoadIqFile");
        return -1;
    }
    Cfg_InitDbgBuf(hnd);
    nIqSize = Cfg_GetDbgBufSize(*hnd);
    v4 = g_stCommonIspDev[nDevId].stBufInfoIqBin[nCh].pVirt;
    if (v4 != NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1c) < 0)
            CamOsPrintf("\0014[%s] load from mem, dev: %u, chn: %u, phys: 0x%llx, virt: %px, size: %u\n", "LIBCAMERA_CameraIspAlgoLoadIqFile",nDevId,nCh, g_stCommonIspDev[nDevId].stBufInfoIqBin[nCh].nPhysAddr,v4, g_stCommonIspDev[nDevId].stBufInfoIqBin[nCh].nBufSize);
    LAB_6002b198:
        uVar1 = cfg_InitBinInfo(*hnd,v4);
        if (*v4 != uVar1)
        {
            IspAlgoReadIqBinH(v4,nIqSize);
            uVar1 = cfg_InitBinInfo(*hnd,v4);
            if (*v4 != uVar1)
            {
                uVar2 = IspLogGetEn();
                if (-1 < (int)(uVar2 << 0x1e))
                    return -1;
                CamOsPrintf("%s, error! checksum = 0x%x, *pIqBuf = 0x%x\n", "LIBCAMERA_CameraIspAlgoLoadIqFile",uVar1,*v4);
                return -1;
            }
        }
        return 0;
    }
    uVar1 = nIqSize + 0x3f;
    if ((int)uVar1 < 0)
        uVar1 = nIqSize + 0x7e;
    uVar1 = uVar1 & 0xffffffc0;
    p0_00 = CamOsContiguousMemAlloc(uVar1);
    local_30 = (int)p0_00;
    iStack_2c = (int)(p0_00 >> 0x20);
    if (local_30 == 0 && iStack_2c == 0)
    {
        uVar1 = IspLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
            return -1;
        p0 = "[%s] alloc failed\n";
    }
    else
    {
        v4 = CamOsMemMap(p0_00,uVar1,0);
        if (v4 != NULL)
        {
            uVar2 = LIBCAMERA_MODULE_CameraReadIqData(nCh,v4,nIqSize);
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
                CamOsPrintf("\0014[%s] load from flash, dev: %u, chn: %u, phys: 0x%llx, virt: %px, size: %u\n" ,"LIBCAMERA_CameraIspAlgoLoadIqFile",nDevId,nCh,p0_00,v4,uVar2);
            if ((int)uVar2 < 1)
            {
                v0 = IspAlgoReadIqBinH(v4,nIqSize);
                uVar2 = IspLogGetEn();
                if ((int)(uVar2 << 0x1f) < 0)
                    CamOsPrintf("Load default iq size = %d, GetDbgBufSize = %d\n",v0,nIqSize);
            }
            *(int *)&g_stCommonIspDev[nDevId].stBufInfoIqBin[nCh].nPhysAddr = local_30;
            *(int *)((int)&g_stCommonIspDev[nDevId].stBufInfoIqBin[nCh].nPhysAddr + 4) = iStack_2c;
            g_stCommonIspDev[nDevId].stBufInfoIqBin[nCh].pVirt = v4;
            g_stCommonIspDev[nDevId].stBufInfoIqBin[nCh].nBufSize = uVar1;
            goto LAB_6002b198;
        }
        CamOsContiguousMemRelease(p0_00);
        uVar1 = IspLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
            return -1;
        p0 = "[%s] mmap failed\n";
    }
    CamOsPrintf(p0,"LIBCAMERA_CameraIspAlgoLoadIqFile");
    return -1;
}

void LIBCAMERA_CameraIspAlgoUnloadIqFile(u32 nDevId, u32 nSensorId, void **hnd)
{
    if (hnd)
    {
        cfg_ReleaseDBGInfo((void *)hnd);
    }
    else if (IspLogGetEn() & 2)
    {
        CamOsPrintf("%s, line:%d error!\n", "LIBCAMERA_CameraIspAlgoUnloadIqFile", 4825);
    }
}

int LIBCAMERA_CameraIspGetAfWinPixelCount(u32 nDevId, int nCh, MS_CAM_AF_WIN_PX_CNT_TYPE_t *pdata)
{
    u8 uVar1;
    u16 uVar2;
    u32 uVar3;
    int iVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    CommonIspChData_t *v3;
    u32 uVar11;
    u32 uVar12;
    IspAfSubWin_t *pIVar13;
    MI_U32 *pMVar14;
    u32 *puVar15;
    u32 b;
    u32 uVar16;
    u32 local_50;
    MS_CAM_AF_WIN_PX_CNT_ONE_ROW *local_4c;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((((nCh < 4) && (pdata != NULL)) && (v3 != NULL)) && ((v3->_stIspSnrInfo.nWidth != 0 && (v3->_stIspSnrInfo.nHeight != 0))))
    {
        if (v3->_stIspCfgAttr.tAfPeakMode.iir1_en == 0)
        {
            uVar3 = 1;
        }
        else
            uVar3 = (u32)(u8)(v3->_stIspCfgAttr.tAfPeakMode.subsample + 1);
        if (v3->_stIspCfgAttr.tAfPeakMode.iir2_en == 0)
        {
            b = 1;
        }
        else
            b = (u32)(u8)(v3->_stIspCfgAttr.tAfPeakMode.subsample + 1);
        uVar2 = v3->_stIspCfgAttr.tAfWin.u16AfRoiMode;
        if (uVar2 == 0)
        {
            pIVar13 = v3->_stIspCfgAttr.tAfWin.AfSubWin;
            pMVar14 = pdata[-1].win_px_cnt[0xf].u32Src2Cnt + 0xf;
            do
            {
                uVar7 = v3->_stIspCfgAttr.tAfWin.u32InHeight;
                uVar9 = v3->_stIspCfgAttr.tAfWin.u32InWidth;
                uVar16 = pIVar13->x_start * uVar9;
                uVar5 = uVar9 * pIVar13->x_end;
                uVar6 = uVar7 * pIVar13->y_start >> 10;
                uVar11 = uVar16 >> 10;
                uVar10 = uVar5 >> 10;
                uVar8 = pIVar13->y_end * uVar7 >> 10;
                if (v3->_stIspCfgAttr.u8AfSource == 0)
                {
                LAB_6002bf0c:
                    uVar6 = ((uVar6 + 3) >> 2) << 1;
                    uVar10 = ((uVar10 + 3) >> 2) * 2 - 3;
                    uVar11 = ((uVar11 + 3) >> 2) << 1;
                    uVar8 = ((uVar8 + 3) >> 2) << 1;
                    if (uVar10 == 0)
                        uVar10 = 1;
                }
                else
                {
                    uVar1 = v3->_stIspCfgAttr.tAfGMode.gmode_en;
                    if (uVar1 != 1)
                    {
                        if (uVar1 != 0)
                            goto LAB_6002bf0c;
                        uVar11 = (uVar16 >> 0xc) << 1;
                        uVar10 = (uVar5 >> 0xc) << 1;
                    }
                    uVar10 = uVar10 - 1;
                    if (uVar10 == 0)
                        uVar10 = 1;
                }
                iVar4 = uVar8 - 2;
                pIVar13 = pIVar13 + 1;
                if (iVar4 == 0)
                    iVar4 = 1;
                iVar4 = (iVar4 + 1) - uVar6;
                uVar5 = ((u32)(uVar10) / (u32)(uVar3));
                uVar6 = ((u32)((uVar3 - 1) + uVar11) / (u32)(uVar3));
                pMVar14[1] = iVar4 * ((uVar5 + 1) - uVar6);
                uVar5 = ((u32)(uVar10) / (u32)(b));
                uVar6 = ((u32)((b - 1) + uVar11) / (u32)(b));
                pMVar14[0x11] = iVar4 * ((uVar5 + 1) - uVar6);
                pMVar14 = pMVar14 + 1;
            } while (&v3->_stIspCfgAttr.tAfFilterAttr != (IspAfFilterAttr_t *)pIVar13);
        }
        else if (uVar2 == 1)
        {
            for (local_50 = 0; uVar5 = local_50 & 0xff, uVar5 < v3->_stIspCfgAttr.tAfWin.u16VerticalBlockNum; local_50 = local_50 + 1)
            {
                puVar15 = &v3->_stIspCfgAttr.tAfWin.AfSubWin[0].x_end;
                local_4c = pdata->win_px_cnt + uVar5;
                do
                {
                    uVar7 = v3->_stIspCfgAttr.tAfWin.u32InHeight;
                    uVar9 = v3->_stIspCfgAttr.tAfWin.u32InWidth;
                    uVar6 = uVar9 * ((IspAfSubWin_t *)(puVar15 + -2))->x_start;
                    uVar8 = uVar9 * *puVar15;
                    uVar10 = uVar7 * v3->_stIspCfgAttr.tAfWin.AfSubWin[uVar5].y_start >> 10;
                    uVar12 = uVar6 >> 10;
                    uVar16 = uVar8 >> 10;
                    uVar11 = v3->_stIspCfgAttr.tAfWin.AfSubWin[uVar5].y_end * uVar7 >> 10;
                    if (v3->_stIspCfgAttr.u8AfSource == 0)
                    {
                    LAB_6002c032:
                        uVar10 = ((uVar10 + 3) >> 2) << 1;
                        uVar16 = ((uVar16 + 3) >> 2) * 2 - 3;
                        uVar12 = ((uVar12 + 3) >> 2) << 1;
                        uVar11 = ((uVar11 + 3) >> 2) << 1;
                        if (uVar16 == 0)
                            uVar16 = 1;
                    }
                    else
                    {
                        uVar1 = v3->_stIspCfgAttr.tAfGMode.gmode_en;
                        if (uVar1 != 1)
                        {
                            if (uVar1 != 0)
                                goto LAB_6002c032;
                            uVar12 = (uVar6 >> 0xc) << 1;
                            uVar16 = (uVar8 >> 0xc) << 1;
                        }
                        uVar16 = uVar16 - 1;
                        if (uVar16 == 0)
                            uVar16 = 1;
                    }
                    iVar4 = uVar11 - 2;
                    puVar15 = puVar15 + 4;
                    if (iVar4 == 0)
                        iVar4 = 1;
                    iVar4 = (iVar4 + 1) - uVar10;
                    uVar6 = ((u32)(uVar16) / (u32)(uVar3));
                    uVar8 = ((u32)((uVar3 - 1) + uVar12) / (u32)(uVar3));
                    local_4c->u32Src1Cnt[0] = iVar4 * ((uVar6 + 1) - uVar8);
                    uVar6 = ((u32)(uVar16) / (u32)(b));
                    uVar8 = ((u32)((b - 1) + uVar12) / (u32)(b));
                    local_4c->u32Src2Cnt[0] = ((uVar6 + 1) - uVar8) * iVar4;
                    local_4c = (MS_CAM_AF_WIN_PX_CNT_ONE_ROW *)(local_4c->u32Src1Cnt + 1);
                } while ((u32 *)&v3->_stIspCfgAttr.tAfFilterAttr.iir1_b2 != puVar15);
            }
        }
        iVar4 = 0;
    }
    else
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetAfWinPixelCount",nDevId,nCh,v3);
        iVar4 = -1;
    }
    return iVar4;
}

int LIBCAMERA_CameraIspGetAeInitStatus(u32 nDevId, int nCh, CusAeInitParam_t *pStatus)
{
    MI_BOOL bVar3;
    MI_S32 (*p_Var4)(MI_U32, SensorPlaneInfo_t *);
    MS_BOOL MVar5;
    u32 uVar6;
    int iVar7;
    char *p0;
    MI_S32 MVar8;
    u32 uVar9;
    MI_U32 MVar10;
    MS_U32 nVifCh;
    CommonIspChData_t *pChData;
    u8 nSensorPlaneMode;
    u32 ulSensorFPS;
    SensorPlaneInfo_t stSensorPlaneInfo;
    SensorPlaneInfo_t stSensorPlaneHdrShortInfo;

    memset(&stSensorPlaneInfo,0,0x90);
    memset(&stSensorPlaneHdrShortInfo,0,0x90);
    ulSensorFPS = 30000;
    nSensorPlaneMode = 0;
    pChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (pChData != NULL)) && (pStatus != NULL))
    {
        MVar5 = COMMON_ISP_SensorBindExist(pChData->_uIspSensorBindId);
        if (MVar5 == 1)
        {
            nCh = COMMON_ISP_GetVifChBySensorId(pChData->_uIspSensorBindId);
            MVar8 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneMode (pChData->_uIspSensorBindId,&nSensorPlaneMode);
            if (MVar8 == 0)
            {
                if (nSensorPlaneMode == 0)
                    goto LAB_0003e2c0;
                MVar8 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn (nCh,&stSensorPlaneHdrShortInfo);
                p_Var4 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn;
                if (MVar8 != 0)
                    goto LAB_0003e276;
                uVar6 = CameraIsp_GetVifHdrChOffset();
                MVar8 = (*p_Var4)(uVar6 + nCh,&stSensorPlaneInfo);
                if (MVar8 != 0)
                {
                    CamOsMemcpy(&stSensorPlaneInfo,&stSensorPlaneHdrShortInfo,0x90);
                }
            }
            else
            {
                nSensorPlaneMode = 0;
            LAB_0003e2c0:
                MVar8 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn(nCh,&stSensorPlaneInfo) ;
                if (MVar8 != 0)
                    goto LAB_0003e276;
                CamOsMemcpy(&stSensorPlaneHdrShortInfo,&stSensorPlaneInfo,0x90);
            }
            uVar6 = IspLogGetEn();
            if ((int)(uVar6 << 0x1c) < 0)
                CamOsPrintf("\0014[%s], short: minG=%d,maxG=%d,minS=%d,maxS=%d,step=%d\n", "LIBCAMERA_CameraIspGetAeInitStatus",stSensorPlaneHdrShortInfo.u32AEGain_min, stSensorPlaneHdrShortInfo.u32AEGain_max, stSensorPlaneHdrShortInfo.u32AEShutter_min, stSensorPlaneHdrShortInfo.u32AEShutter_max, stSensorPlaneHdrShortInfo.u32AEShutter_step);
            uVar6 = IspLogGetEn();
            if ((int)(uVar6 << 0x1c) < 0)
                CamOsPrintf("\0014[%s], long: minG=%d,maxG=%d,minS=%d,maxS=%d,step=%d\n", "LIBCAMERA_CameraIspGetAeInitStatus",stSensorPlaneInfo.u32AEGain_min, stSensorPlaneInfo.u32AEGain_max,stSensorPlaneInfo.u32AEShutter_min, stSensorPlaneInfo.u32AEShutter_max,stSensorPlaneInfo.u32AEShutter_step);
            MVar8 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetFPS (pChData->_uIspSensorBindId,&ulSensorFPS);
            bVar3 = 1;
            nVifCh = nCh;
            if (MVar8 != 0)
            {
                uVar6 = IspLogGetEn();
                if ((int)(uVar6 << 0x1f) < 0)
                    CamOsPrintf("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
                uVar6 = IspLogGetEn();
                if ((int)(uVar6 << 0x1f) < 0)
                {
                    pChData = (CommonIspChData_t *)pChData->_uIspSensorBindId;
                    nDevId = 0x18f9;
                    p0 = "%s, line:%d DRV_SENSOR_IF_GetFPS error (Channel, SensorPadID) = (%d, %d)!\n";
                    goto LAB_0003e294;
                }
                goto LAB_0003e276;
            }
        }
        else
            bVar3 = 0;
        CamOsMemset(pStatus,0,0x70);
        pStatus->Size = 0x70;
        pStatus->shutter = 300;
        if (bVar3)
        {
            if (nSensorPlaneMode != 0)
                nVifCh = nVifCh + 1;
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUs(nVifCh,&pStatus->shutter);
            g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetGain(nVifCh,&pStatus->sensor_gain);
            pStatus->shutter_step = stSensorPlaneInfo.u32AEShutter_step;
            pStatus->shutter_min = stSensorPlaneInfo.u32AEShutter_min / 1000;
            pStatus->shutter_max = stSensorPlaneInfo.u32AEShutter_max / 1000;
            pStatus->sensor_gain_min = stSensorPlaneInfo.u32AEGain_min;
            pStatus->sensor_gain_max = stSensorPlaneInfo.u32AEGain_max;
            pStatus->shutterHDRShort_step = stSensorPlaneHdrShortInfo.u32AEShutter_step;
            pStatus->shutterHDRShort_min = stSensorPlaneHdrShortInfo.u32AEShutter_min / 1000;
            pStatus->shutterHDRShort_max = stSensorPlaneHdrShortInfo.u32AEShutter_max / 1000;
            pStatus->sensor_gainHDRShort_min = stSensorPlaneHdrShortInfo.u32AEGain_min;
        }
        else
        {
            uVar6 = IspLogGetEn();
            if ((int)(uVar6 << 0x1e) < 0)
                CamOsPrintf("\n%s, Sensor bind id:%d is not exist!!!!!! \n", "LIBCAMERA_CameraIspGetAeInitStatus",pChData->_uIspSensorBindId);
            pStatus->shutter_step = 0x39de;
            pStatus->shutter_min = 0x73bc;
            pStatus->sensor_gain_min = 0x400;
            pStatus->shutter_max = 0x13de4355;
            pStatus->sensor_gain = 0x400;
            pStatus->sensor_gain_max = 0x2c400;
            stSensorPlaneHdrShortInfo.u32AEGain_max = 0;
            pStatus->shutterHDRShort_step = 0;
            pStatus->shutterHDRShort_min = 0;
            pStatus->shutterHDRShort_max = 0;
            pStatus->sensor_gainHDRShort_min = 0;
        }
        pStatus->sensor_gainHDRShort_max = stSensorPlaneHdrShortInfo.u32AEGain_max;
        pStatus->isp_gain = 0x400;
        MVar5 = COMMON_ISP_IsRgbIrType(pChData->_stIspCfgAttr.eSnrRgbIrId);
        MVar10 = 0x3ffff;
        if (MVar5 != 0)
            MVar10 = 0x3fff;
        pStatus->isp_gain_max = MVar10;
        pStatus->FNx10 = 0x10;
        pStatus->fps = ulSensorFPS;
        pStatus->AvgBlkX = 0x80;
        pStatus->AvgBlkY = 0x5a;
        uVar9 = _IspGetDelayValidStatsFrame(pChData);
        pStatus->u32SensorDelayValidStatsFrame = uVar9;
        iVar7 = 0;
    }
    else
    {
        uVar6 = IspLogGetEn();
        if ((int)(uVar6 << 0x1e) < 0)
        {
            p0 = "[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n";
        LAB_0003e294:
            CamOsPrintf(p0,"LIBCAMERA_CameraIspGetAeInitStatus",nDevId,nCh,pChData);
        }
    LAB_0003e276:
        iVar7 = -1;
    }
    return iVar7;
}

int CameraSetEarlyAwbDone(u32 nDevId, u32 nCh, MS_CAM_EARLY_AWB_DONE_T *ptIspEarlyAwbDone)
{
    u32 uVar1;
    int iVar2;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((nCh < 4) && (v3 != NULL))
    {
        if (ptIspEarlyAwbDone->bCamEarlyAwbDoneEn == 1)
        {
            v3->_uIspCus3aFlag = v3->_uIspCus3aFlag | 0x200;
            v3->_stIspCfgAttr.earlyAwbDone.ratio = ptIspEarlyAwbDone->nCamEarlyAwbDoneRatio;
        }
        else
        {
            v3->_uIspCus3aFlag = v3->_uIspCus3aFlag & 0xfffffdff;
            v3->_stIspCfgAttr.earlyAwbDone.ratio = 100;
        }
        iVar2 = 0;
        v3->_stIspCfgAttr.earlyAwbDone.dirty = 1;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n","CameraSetEarlyAwbDone",nDevId, nCh,v3);
        iVar2 = -1;
    }
    return iVar2;
}

int LIBCAMERA_CameraIspGetDoAeCount(u32 nDevId, int nCh, MS_U32 *puDoAeCount)
{
    u32 uVar1;
    int iVar2;
    CommonIspChData_t *v3;

    v3 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 4) && (puDoAeCount != NULL)) && (v3 != NULL))
    {
        iVar2 = 0;
        *puDoAeCount = v3->u32DoAeCount;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetDoAeCount",nDevId,nCh,v3);
        iVar2 = -1;
    }
    return iVar2;
}

int LIBCAMERA_CameraIspGetIqSize(u32 uDevId, u32 uChnId, MS_U32 *pu32IqSize)
{
    CommonIspChData_t *pIspChData = g_stCommonIspDev[uDevId]._pIspChDatas[uChnId];
    FrameBufferInfo_t *pstIqBuf;
    MS_U32 uIqIdx = 0;
    MS_U32 nSize;

    if (uDevId != 0 || uChnId > 3 || pu32IqSize == NULL || pIspChData == NULL)
    {
        if (IspLogGetEn() & 2)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pu32IqSize:%px pIspChData:%px\n","LIBCAMERA_CameraIspGetIqSize",uDevId,uChnId,pu32IqSize,pIspChData);
        return -1;
    }
    if (COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId))
        uIqIdx = pIspChData->_uIspSensorBindId;
    pstIqBuf = &g_stCommonIspDev[uDevId].stBufInfoIqBin[uIqIdx];
    if (uIqIdx > 2 || pstIqBuf == NULL)
    {
        if (IspLogGetEn() & 2)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, uIqfileIndex = %u, pIqBinBufferInfo = %px\n","LIBCAMERA_CameraIspGetIqSize",uDevId,uChnId,uIqIdx,pstIqBuf);
        return -1;
    }
    if (pstIqBuf->pVirt == NULL)
    {
        if (IspLogGetEn() & 1)
            CamOsPrintf("[%s] Iq buffer not ready\n","LIBCAMERA_CameraIspGetIqSize");
        if (pIspChData->_pIsp3aCfgBufHnd == NULL)
        {
            if (IspLogGetEn() & 2)
                CamOsPrintf("[%s] _pIsp3aCfgBufHnd was NULL\n","LIBCAMERA_CameraIspGetIqSize");
            return -1;
        }
        nSize = (Cfg_GetDbgBufSize(pIspChData->_pIsp3aCfgBufHnd) + 63) / 64 * 64;
    }
    else
    {
        nSize = pstIqBuf->nBufSize;
    }
    *pu32IqSize = nSize;
    return 0;
}

int LIBCAMERA_CameraReadIqDataToUpperLayer(u32 uDevId, u32 uChnId, void *pIqDataBufferFromUpper)
{
    MS_BOOL MVar1;
    u32 uVar2;
    u32 uVar3;
    char *p0;
    int iVar4;
    u32 uVar5;
    u32 uVar6;
    void *pvVar7;
    char *pcVar8;
    CommonIspChData_t *v4;
    u64 p0_00;

    v4 = g_stCommonIspDev[uDevId]._pIspChDatas[uChnId];
    if ((((uDevId == 0) && (uChnId < 4)) && (pIqDataBufferFromUpper != NULL)) && (v4 != NULL))
    {
        MVar1 = COMMON_ISP_SensorBindExist(v4->_uIspSensorBindId);
        uVar2 = 0;
        if ((MVar1 == 0) || (uVar2 = v4->_uIspSensorBindId, uVar2 < 3))
        {
            pvVar7 = g_stCommonIspDev[0].stBufInfoIqBin[uVar2].pVirt;
            if (pvVar7 != NULL)
            {
                CamOsCopyToUpperLayer(pIqDataBufferFromUpper,pvVar7,g_stCommonIspDev[0].stBufInfoIqBin[uVar2].nBufSize) ;
                return 0;
            }
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("[%s] Iq buffer not ready\n","LIBCAMERA_CameraReadIqDataToUpperLayer");
            if (v4->_pIsp3aCfgBufHnd == NULL)
            {
                uVar2 = IspLogGetEn();
                if (-1 < (int)(uVar2 << 0x1e))
                    return -1;
                pcVar8 = "LIBCAMERA_CameraReadIqDataToUpperLayer";
                p0 = "[%s] _pIsp3aCfgBufHnd was NULL\n";
            }
            else
            {
                iVar4 = Cfg_GetDbgBufSize(v4->_pIsp3aCfgBufHnd);
                uVar3 = iVar4 + 0x3f;
                if ((int)uVar3 < 0)
                    uVar3 = iVar4 + 0x7e;
                uVar3 = uVar3 & 0xffffffc0;
                p0_00 = CamOsContiguousMemAlloc(uVar3);
                if (p0_00 == 0)
                {
                    uVar2 = IspLogGetEn();
                    if (-1 < (int)(uVar2 << 0x1e))
                        return -1;
                    pcVar8 = "LIBCAMERA_CameraReadIqDataToUpperLayer";
                    p0 = "[%s] alloc failed\n";
                }
                else
                {
                    pvVar7 = CamOsMemMap(p0_00,uVar3,0);
                    if (pvVar7 != NULL)
                    {
                        uVar5 = LIBCAMERA_MODULE_CameraReadIqData(uVar2,pvVar7,iVar4);
                        uVar6 = IspLogGetEn();
                        if ((uVar6 & 8) != 0)
                            CamOsPrintf("\0014[%s] load from flash, dev: %u, chn: %u, phys: 0x%llx, virt: %px, size: %u\n" ,"LIBCAMERA_CameraReadIqDataToUpperLayer",0,uChnId,p0_00,pvVar7,uVar5);
                        CamOsCopyToUpperLayer(pIqDataBufferFromUpper,pvVar7,uVar3);
                        uVar5 = IspLogGetEn();
                        if ((int)(uVar5 << 0x1c) < 0)
                            CamOsPrintf("\0014[%s] dev: %u, chn: %u release IqBufferInfo\n", "LIBCAMERA_CameraReadIqDataToUpperLayer",v4->_uIspDevId,uVar2);
                        CamOsMemUnmap(pvVar7,uVar3);
                        CamOsContiguousMemRelease(p0_00);
                        return 0;
                    }
                    CamOsContiguousMemRelease(p0_00);
                    uVar2 = IspLogGetEn();
                    if (-1 < (int)(uVar2 << 0x1e))
                        return -1;
                    pcVar8 = "LIBCAMERA_CameraReadIqDataToUpperLayer";
                    p0 = "[%s] mmap failed\n";
                }
            }
            CamOsPrintf(p0,pcVar8);
        }
        else
        {
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1e) < 0)
                CamOsPrintf("[%s] invalid param, uIqfileIndex = %u, pIqDataBufferFromUpper = %px\n", "LIBCAMERA_CameraReadIqDataToUpperLayer",uVar2,pIqDataBufferFromUpper);
        }
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIqDataBufferFromUpper:%px pIspChData:%px\n", "LIBCAMERA_CameraReadIqDataToUpperLayer",uDevId,uChnId,pIqDataBufferFromUpper,v4);
    }
    return -1;
}
