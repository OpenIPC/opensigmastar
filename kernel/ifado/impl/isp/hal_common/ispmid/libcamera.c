#include "../../../common/hal_common/mhal_common.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../../../common/hal_common/mhal_earlyinit_para.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../isplog.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../../../../interface/include/isp/mhal_vpe_isp.h"
#include "../libcamera.h"
#include "../libcamera_iq_struct.h"
#include "../mload_common.h"
#include "../ifado/hal_mload.h"
#include "../mdrv_mload.h"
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
#include "../drv_isp_shadow.h"
#include "../ifado/dbg_id.h"
#include "../drv_ms_rwcfg.h"
#include "../iq_utility.h"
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
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../isp_utility.h"
#include "../drv_isrcb.h"
#include "../../../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../../../vif/drv/pub/drv_vif_internal.h"
#include "../../../../interface/include/vif/mi_vif_internal.h"
#include "../libcamera_private.h"
#include "../../../../interface/include/isp/mi_isp_internal.h"
#include "../common_isp.h"
#include "../ifado/iq_struct.h"
#include "../ifado/iq_regset.h"
#include "../drv_cam_autoexposure_simple.h"
#include "../drv_cam_autowhitebalance_simple.h"
#include "../ifado/hal_interrupt_handler.h"

int CameraSetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata);
int CameraGetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata);
u16 _LIBCAMERA_IspMidReadResolutionId(void);
void _LIBCAMERA_IspMidReadChipInfo(void);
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
int LIBCAMERA_CameraIspAlgoLoadIqFile(u32 nDevId, void **hnd);
void LIBCAMERA_CameraIspAlgoUnloadIqFile(u32 nDevId, void **hnd);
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
void LIBCAMERA_CmdqBufModeRegWM(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal, ushort nMask);
void LIBCAMERA_CmdqBufModeRegW(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal);
uint LIBCAMERA_CmdqBufModeRegWMaskMulti(uint nDevId, IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, ushort u16Size);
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
static u32 g_nHdrRingDivider[1];
void LIBCAMERA_CameraIspAlgoDoAe(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
void LIBCAMERA_CameraIspAlgoDoAwb(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats);
int LIBCAMERA_ImageStoreEnable(u32 nDevId, u32 nCh, MS_CAM_ISP_OUT_IMAGE *data);
int LIBCAMERA_ConfigCaptureStart(CommonIspChData_t *pIspChData);
int LIBCAMERA_ConfigCaptureEnd(CommonIspChData_t *pIspChData);
u32 LIBCAMERA_CameraIspGetHistDelayIndex(int param_1, int param_2, int *param_3);
int CameraInit(u32 nDevId);
int CameraDeInit(u32 nDevId);

void LIBCAMERA_IspMidSetHdrRingDivider(u32 nDevId, u32 nDiv)
{
    u32 u32Val;

    if (nDiv != 0)
    {
        g_nHdrRingDivider[nDevId] = nDiv;
    }
    u32Val = IspLogGetEn();
    if (u32Val & 1)
    {
        CamOsPrintf("[%s][%d] HDR Ring Divider = %d\n", __FUNCTION__, nDevId,
                    g_nHdrRingDivider[nDevId]);
        return;
    }
    return;
}

u32 LIBCAMERA_IspMidGetHdrRingDivider(u32 nDevId)
{
    u32 u32Val;

    u32Val = g_nHdrRingDivider[nDevId];
    if (u32Val == 0)
    {
        u32Val = 4;
    }
    return u32Val;
}

u8 LIBCAMERA_IspMidIsFrameMode(CameraMode_e eMode)
{
    if (eFrameModeHDR < eMode)
    {
        return eMode - eFrameModeYUV < 3;
    }
    return eRealTimeModeHDR < eMode;
}

int CameraSetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata)
{
    u8 u8Val;
    DRV_ISP_HANDLE handle;
    int s32Val;
    CommonIspChData_t *pVal;
    MS_CAM_HISTO_SOURCE_e *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = pdata;
    handle = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pdata != (MS_CAM_HISTO_SOURCE_e *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (handle != (DRV_ISP_HANDLE)0))
    {
        *(u8 *)&(pVal->_stIspCfgAttr).histoSource = (u8)(*pdata);
        u8Val = LIBCAMERA_IspMidIsFrameMode(pVal->_eIspRunMode);
        if (u8Val == 0)
        {
            s32Val = DrvIspSetHistoSource(handle, (u8 *)pdata);
            return s32Val;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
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
    int s32Val;

    s32Val = DRV_ISP_IsHwPost3dnr();
    return s32Val != 0;
}

void LIBCAMERA_IspWqApplyDGain(void *pParam, u32 nIqGroup)
{
    u8 u8Val;
    DRV_ISP_HANDLE handle;
    u32 u32Val;
    CommonIspChData_t *pVal;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;

    u32Val = *(u32 *)pParam;
    handle = DRV_ISP_GetHandle(u32Val);
    if (((handle != (DRV_ISP_HANDLE)0) &&
         (pVal = g_stCommonIspDev[u32Val]._pIspChDatas[*(int *)((int)pParam + 4)],
          pVal != (CommonIspChData_t *)0)) &&
        (pVal->_bIspChnEn != 0))
    {
        u32Val = 0;
        pVal->nIspApplyDgainResult = 0;
        pVal->u32ApplyDGainCnt = pVal->u32ApplyDGainCnt + 1;
        CamOsMemcpy(&u32Val2, (void *)((int)pParam + 0x38), 4);
        CamOsMemcpy(&u32Val3, (void *)((int)pParam + 0x3c), 4);
        CamOsMemcpy(&u32Val4, (void *)((int)pParam + 0x40), 4);
        u8Val = LIBCAMERA_IspMidIsPost3dnr(pVal->_eIspRunMode, (pVal->stHdrCfg).eHDRMode);
        if (u8Val == 0)
        {
            u32Val = u32Val2;
            u32Val2 = 0;
        }
        DRV_ISP_ApplyDGain(handle, (IqWbgCfg_t *)((u8 *)pParam + 12), u32Val, u32Val2, u32Val3, u32Val4, 10);
    }
    return;
}



u8 LIBCAMERA_IspMidMaskIspInput(u32 nDevId, CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn)
{
    u8 u8Val;
    DRV_ISP_HANDLE handle;
    u32 u32Val;

    handle = DRV_ISP_GetHandle(nDevId);
    if ((handle == (DRV_ISP_HANDLE)0) || (g_nIspDbgSkipFuncFlag & 0x20000))
    {
        u8Val = 0;
    }
    else
    {
        u32Val = DRV_ISP_SetIspInputMask(handle, nPipe, (u32)u8MaskEn, 1, (g_nIspDbgSkipFuncFlag & 0x3ffff) >> 0x11);
        u8Val = (u8)u32Val;
    }
    return u8Val;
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
    return;
}




void LIBCAMERA_CameraIspApplyIq(CommonIspDev_t *pIspMidHandler, u32 nChIndex, u32 nIqGroup, u32 utIq_index, u32 utIqPerFrame_index)
{
    MS_U16 stMSU16;
    MS_BOOL nLoadAllMode;
    u8 u8Val;
    u32 u32Val;
    DRV_ISP_HANDLE handle;
    MS_U32 stMSU32;
    void *pVal;
    u32 u32Val2;
    int s32Val;
    MloadCmdqIf_t *pCmdqIF;
    CommonIspChData_t *pIspChData;
    void *src;

    pIspChData = pIspMidHandler->_pIspChDatas[nChIndex];
    if ((pIspChData == (CommonIspChData_t *)0) || (pIspChData->_bIspChnEn == 0))
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return;
        }
        CamOsPrintf("%s, line:%d error! nCh %d\n", __FUNCTION__, 0x223, nChIndex);
        return;
    }
    handle = DRV_ISP_GetHandle(pIspChData->_uIspDevId);
    if (handle == (DRV_ISP_HANDLE)0)
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return;
        }
        CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, 0x22c);
        return;
    }
    u8Val = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
    if (u8Val == 0)
    {
        stMSU32 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId);
        if (stMSU32 < 2)
        {
            nLoadAllMode = false;
        }
        else
        {
            nLoadAllMode = true;
        }
    }
    else
    {
        nLoadAllMode = true;
    }
    if (nIqGroup == 1)
    {
        pIspChData->nIspApplyIqResultFS = 0;
        pIspChData->u32ApplyIQFsCnt = pIspChData->u32ApplyIQFsCnt + 1;
        stMSU16 = (pIspChData->IqNE0).dummy2;
        if ((pIspChData->_uIspCtrlFlag & 3) == 0)
        {
            if (stMSU16 != 0xdb)
            {
                COMMON_ISP_ApplyBypassMode(pIspChData, 1);
            }
        }
        else if (stMSU16 != 0xdb)
        {
            LIBCAMERA_CameraIspApplyIqShadow(handle, &pIspChData->tIq[utIq_index].tIqOutput.tIsp, eCameraIqGroup0_FS, nLoadAllMode,
                                             pIspChData->tIqShdPerFrame + utIqPerFrame_index);
        }
    }
    else
    {
        if ((nIqGroup & 0xf0) != 0)
        {
            pIspChData->nIspApplyIqResultFS = 0;
            pIspChData->u32ApplyIQFsCnt = pIspChData->u32ApplyIQFsCnt + 1;
            if (((pIspChData->_uIspCtrlFlag & 3) != 0) && ((pIspChData->IqNE0).dummy2 != 0xdb))
            {
                if (nIqGroup & 0x10)
                {
                    LIBCAMERA_CameraIspApplyIqShadow(handle, &pIspChData->tIq[utIq_index].tIqOutput.tIsp, eCameraIqSegment1,
                                                     nLoadAllMode, pIspChData->tIqShdPerFrame + utIqPerFrame_index);
                }
                if (nIqGroup & 0x20)
                {
                    LIBCAMERA_CameraIspApplyIqShadow(handle, &pIspChData->tIq[utIq_index].tIqOutput.tIsp, eCameraIqSegment2,
                                                     nLoadAllMode, pIspChData->tIqShdPerFrame + utIqPerFrame_index);
                }
                if (nIqGroup & 0x40)
                {
                    LIBCAMERA_CameraIspApplyIqShadow(handle, &pIspChData->tIq[utIq_index].tIqOutput.tIsp, eCameraIqSegment3,
                                                     nLoadAllMode, pIspChData->tIqShdPerFrame + utIqPerFrame_index);
                }
                if (nIqGroup & 0x80)
                {
                    LIBCAMERA_CameraIspApplyIqShadow(handle, &pIspChData->tIq[utIq_index].tIqOutput.tIsp, eCameraIqSegment4,
                                                     nLoadAllMode, pIspChData->tIqShdPerFrame + utIqPerFrame_index);
                }
            }
        }
        if ((nIqGroup & 0xf1) == 0)
        {
            return;
        }
    }
    if ((((pIspChData->_uIspCtrlFlag & 12) == 0) || ((pIspChData->IqNE0).dummy2 == 0xdb)) ||
        (nIqGroup == 0x10))
    {
        pIspChData->nIspMloadFireResult = -1;
        return;
    }
    pVal = IspMLoadConvertBuffAddr(8, pIspChData->tIqMloadPerFrame + utIqPerFrame_index);
    if (pVal != (void *)0)
    {
        src = (pIspChData->stIspWdrBufPoolInfo).pVirt;
        u32Val2 = IspMLoadGetWdrSize();
        CamOsMemcpy(pVal, src, u32Val2);
    }
    pVal = (pIspChData->stIspWdrBufPoolInfo).pVirt;
    u32Val2 = IspMLoadGetWdrSize();
    (*(pIspMidHandler->_stIspMemAlloc).flush_cache)(pVal, u32Val2);
    pCmdqIF = (MloadCmdqIf_t *)0;
    if ((pIspMidHandler->stIspRegCmdqIf).RegWM !=
        NULL)
    {
        pCmdqIF = &pIspMidHandler->stIspRegCmdqIf;
    }
    if (nLoadAllMode)
    {
        if (nIqGroup & 1)
        {
            if (pIspChData->nIspMloadFireResult != -1)
                goto next;
            u32Val2 = 0x81;
        }
        else
        {
            if ((nIqGroup & 0xe0) == 0)
                goto next;
            u32Val2 = (nIqGroup & 0xe0) << 4 | 1;
        }
    }
    else
    {
        u32Val2 = 1;
    }
    s32Val = IspMloadCombieSet(pIspChData->_hIspMloadHnd,
                               pIspChData->tIqMloadPerFrame + utIqPerFrame_index, pCmdqIF, u32Val2);
    pIspChData->nIspMloadFireResult = s32Val;
next:
    if (pIspChData->nIspMloadFireResult == 0)
    {
        pIspChData->u32MloadProcCnt = pIspChData->u32MloadProcCnt + 1;
    }
    else if (nLoadAllMode)
    {
        pIspChData->u32MloadLostCnt = pIspChData->u32MloadLostCnt + 1;
    }
    return;
}







int LIBCAMERA_CameraIspAlgoGetAeHdrModeBySensorGainShutter(u32 u32ae_gain_ctl_num, u32 u32ae_shutter_ctl_num, MS_U8 eRunningMode, MS_U8 *pu8hdr_mode)
{
    *pu8hdr_mode = 0;
    return 0;
}

int LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param)
{
    output_param->Shutter = input_param->Shutter;
    output_param->SensorGain = input_param->SensorGain;
    return 0;
}

int LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversion(u32 nVifCh, CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    u32 u32Val;
    u32 u32Val2;
    MS_U32 stMSU32;
    int s32Val;
    ISP_AE_HDR_Linear_Conversion_Output_t stISPAEHDRLinearConver;
    ISP_AE_HDR_Linear_Conversion_Input_t stISPAEHDRLinearConver2;
    SensorPlaneInfo_t stSensorPlaneInfo;

    memset(&stSensorPlaneInfo, 0, 0x90);
    memset(&stISPAEHDRLinearConver2, 0, 0x44);
    memset(&stISPAEHDRLinearConver, 0, 0x1c);
    if (pIspChData == (CommonIspChData_t *)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            u32Val2 = 0x3b0;
        next:
            CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, u32Val2);
        }
    }
    else
    {
        if (nVifCh < 0x25)
        {
            stISPAEHDRLinearConver2.FNx10 = (u32)(pIspChData->tAe).tAeOutput.FNx10;
            stISPAEHDRLinearConver2.Shutter = (pIspChData->tAe).tAeOutput.Shutter;
            stISPAEHDRLinearConver2.SensorGain = (pIspChData->tAe).tAeOutput.SensorGain;
            stISPAEHDRLinearConver2.IspGain = (pIspChData->tAe).tAeOutput.IspGain;
            (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn)(nVifCh, &stSensorPlaneInfo);
            (pIspChData->tAe).tAeInitParam.shutter_min = (MS_U16)(stSensorPlaneInfo.u32AEShutter_min / 1000);
            (pIspChData->tAe).tAeInitParam.shutter_max = stSensorPlaneInfo.u32AEShutter_max / 1000;
            (pIspChData->tAe).tAeInitParam.shutter_step = stSensorPlaneInfo.u32AEShutter_step;
            (pIspChData->tAe).tAeInitParam.sensor_gain_min = (MS_U16)stSensorPlaneInfo.u32AEGain_min;
            (pIspChData->tAe).tAeInitParam.sensor_gain_max = stSensorPlaneInfo.u32AEGain_max;
            (pIspChData->tAe).tAeInitParam.isp_gain = 0x400;
            bVal = COMMON_ISP_IsRgbIrType((pIspChData->_stIspCfgAttr).eSnrRgbIrId);
            stMSU32 = 0x3ffff;
            if (bVal != 0)
            {
                stMSU32 = 0x3fff;
            }
            (pIspChData->tAe).tAeInitParam.isp_gain_max = stMSU32;
            s32Val = LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversionParam(&stISPAEHDRLinearConver2, &stISPAEHDRLinearConver);
            if ((g_nIspDbgSkipFuncFlag & 1) == 0 && s32Val == 0)
            {
                (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetUs)(nVifCh, stISPAEHDRLinearConver.Shutter);
                (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetGain)(nVifCh, stISPAEHDRLinearConver.SensorGain);
                s32Val = 0;
            }
            else
            {
                s32Val = 0;
            }
            goto next2;
        }
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            u32Val2 = 0x3b6;
            goto next;
        }
    }
    s32Val = -1;
next2:
    return s32Val;
}

void LIBCAMERA_CameraIspAlgo3aIqInit(CommonIspChData_t *pIspChData)
{
    u16 u16Val;
    u16 u16Val2;
    u16 u16Val3;
    u16 u16Val4;
    u16 u16Val5;
    MS_BOOL bVal;
    MS_U32 stMSU32;
    AeHandle stAeHandle;
    AwbHandle stAwbHandle;
    iq_handle_t *handle;
    IqCfgHandle stIqCfgHandle;
    u16 u16Val6;
    MS_U32 stMSU322;
    MS_U32 stMSU323;
    u32 u32Val;
    u32 u32Val2;
    SensorShutterInfo_t stShutterInfo;

    static const IQDEBUG_t tIqDbgDefault = {
        .IQ_DEBUG_ENABLE_IQ = 1,
        .IQ_DEBUG_TBLSCAL = 16,
        .IQ_DEBUG_ISOIND = 16,
        .IQ_DEBUG_LOCWDR_TblSmooth = 10,
        .IQ_DEBUG_IRIDX_THRD_0 = 45,
        .IQ_DEBUG_IRIDX_THRD_1 = 63,
        .IQ_DEBUG_IRIDX_THRD_2 = 71,
        .IQ_DEBUG_IRIDX_THRD_3 = 150,
        .IQ_DEBUG_IRIDX_THRD_4 = 200,
    };
    AeInitParam_t local_98;

    u32Val2 = pIspChData->_uIspDevId;
    memset(&stShutterInfo, 0, sizeof(stShutterInfo));
    if (pIspChData == (CommonIspChData_t *)0)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
    }
    else
    {
        stMSU322 = pIspChData->_u32IspSnrMinGainInfo;
        stMSU323 = pIspChData->_u32IspSnrMaxGainInfo;
        bVal = COMMON_ISP_IsRgbIrType((pIspChData->_stIspCfgAttr).eSnrRgbIrId);
        u16Val = (pIspChData->tAwb).tAwbOutput.tGain.nRgain;
        local_98.sensor_id[0] = 0;
        if (bVal == 0)
        {
            local_98.isp_gain_max = 0x3ffff;
        }
        else
        {
            local_98.isp_gain_max = 0x3fff;
        }
        u16Val2 = (pIspChData->_stIspCfgAttr).u16IQWidth;
        local_98.fps = pIspChData->_u32IspSnrFpsInfo;
        u16Val3 = (pIspChData->_stIspCfgAttr).u16IQHeight;
        local_98.isp_gain = 0x400;
        u16Val4 = (pIspChData->tAwb).tAwbOutput.tGain.nGbgain;
        local_98.sensor_gain = 0x400;
        u16Val6 = (pIspChData->tAwb).tAwbOutput.tGain.nBgain;
        local_98.shutter = 300;
        local_98.FNx10 = 0x12;
        local_98.Size = 0x6c;
        stMSU32 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
        CamOsMemcpy(&stShutterInfo, &pIspChData->_stIspSnrShutterInfo, sizeof(stShutterInfo));
        local_98.sensor_gainHDRShort_min = 0;
        local_98.sensor_gain_min = (MS_U16)stMSU322;
        local_98.sensor_gainHDRShort_max = 0;
        local_98.shutterHDRShort_min = 0;
        local_98.shutter_min = (MS_U16)(stShutterInfo.min / 1000);
        local_98.shutterHDRShort_max = 0;
        local_98.shutterHDRShort_step = 0;
        local_98.shutter_max = stShutterInfo.max / 1000;
        local_98.shutter_step = stShutterInfo.step;
        local_98.sensor_gain_max = stMSU323;
        bVal = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
        if (bVal != 0)
        {
            (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUs)(stMSU32, &local_98.shutter);
            (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetGain)(stMSU32, &local_98.sensor_gain);
        }
        (pIspChData->tAe).tAeDbg.AE_DEBUG_ENABLE_AE = 1;
        (pIspChData->tAe).tAeDbg.AE_DEBUG_LEVEL = 0;
        g_stIspAlgoInputHnd[u32Val2].ae.tAEDebug = &(pIspChData->tAe).tAeDbg;
        u16Val5 = (pIspChData->_stIspCfgAttr).tAeWin.u2BlkNum_y;
        g_stIspAlgoInputHnd[u32Val2].ae.AvgBlkX = (u32)(pIspChData->_stIspCfgAttr).tAeWin.u2BlkNum_x;
        g_stIspAlgoInputHnd[u32Val2].ae.AvgBlkY = (u32)u16Val5;
        (pIspChData->tAe).tAeOutput.FNx10 = 0x12;
        (pIspChData->tAe).tAeOutput.CurYx10 = 100;
        if ((pIspChData->tAe).hAe == (AeHandle)0)
        {
            ISPMID_INFO(KERN_WARNING "AeInit ==> Init Fps = %4u\n", local_98.fps);
            stAeHandle = DrvAeInit(pIspChData->_pIsp3aCfgBufHnd, &local_98, &g_stIspAlgoInputHnd[u32Val2].ae,
                                   &(pIspChData->tAe).tAeOutput);
            (pIspChData->tAe).hAe = stAeHandle;
        }
        (pIspChData->tAwb).tAwbDbg.AWB_DEBUG_AWB_ENABLE = 1;
        (pIspChData->tAwb).tAwbDbg.AWB_DEBUG_LEVEL = 0;
        g_stIspAlgoInputHnd[u32Val2].awb.tAWBDebug = &(pIspChData->tAwb).tAwbDbg;
        if (u16Val >= 0x400 && u16Val < 0x2000 && u16Val4 >= 0x400 && u16Val4 < 0x2000 && u16Val6 >= 0x400 && u16Val6 < 0x2000)
        {
            g_stIspAlgoInputHnd[u32Val2].awb.InitRgain = u16Val;
            g_stIspAlgoInputHnd[u32Val2].awb.InitGgain = u16Val4;
        }
        else
        {
            g_stIspAlgoInputHnd[u32Val2].awb.InitRgain = 0x400;
            g_stIspAlgoInputHnd[u32Val2].awb.InitGgain = 0x400;
            u16Val6 = 0x400;
        }
        g_stIspAlgoInputHnd[u32Val2].awb.InitBgain = u16Val6;
        if ((pIspChData->tAwb).hAwb == (AwbHandle)0)
        {
            stAwbHandle = DrvAwbInit(pIspChData->_pIsp3aCfgBufHnd, &g_stIspAlgoInputHnd[u32Val2].awb,
                                     &(pIspChData->tAwb).tAwbOutput);
            (pIspChData->tAwb).hAwb = stAwbHandle;
        }
        pIspChData->_uIspIqActIndex = 0;
        CamOsMemcpy(&pIspChData->tIq[0].tIqDbg, (void *)&tIqDbgDefault, 0x98);
        g_stIspAlgoInputHnd[u32Val2].iq.nSize = 0xa8;
        g_stIspAlgoInputHnd[u32Val2].iq.nFrameCount = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.nBV = (pIspChData->tAe).tAeOutput.i4BVx16384;
        g_stIspAlgoInputHnd[u32Val2].iq.nIspGain = (pIspChData->tAe).tAeOutput.IspGain;
        stMSU322 = (pIspChData->tAe).tAeOutput.IspGainHDR;
        g_stIspAlgoInputHnd[u32Val2].iq.nChipTemp = 0x24;
        g_stIspAlgoInputHnd[u32Val2].iq.nSensorTemp = 0x24;
        g_stIspAlgoInputHnd[u32Val2].iq.tAvgs = (ISPAESample_t *)0;
        g_stIspAlgoInputHnd[u32Val2].iq.nIspGainHDR = stMSU322;
        g_stIspAlgoInputHnd[u32Val2].iq.nColorTemp = 0x16a8;
        g_stIspAlgoInputHnd[u32Val2].iq.nAwbRx1024 = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nWdrRatiox1024 = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nIrindex = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.nTotalGain = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nCropSizeW = (u32)u16Val2;
        g_stIspAlgoInputHnd[u32Val2].iq.nAwbGx1024 = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nAwbBx1024 = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nCurHDRRatio[1] = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nCropSizeH = (u32)u16Val3;
        g_stIspAlgoInputHnd[u32Val2].iq.nAvgBlkX = 0x10;
        g_stIspAlgoInputHnd[u32Val2].iq.nAvgBlkY = 0x10;
        g_stIspAlgoInputHnd[u32Val2].iq.nDegree = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.nGMBlendRatio = 0x200;
        g_stIspAlgoInputHnd[u32Val2].iq.nPreHDRRatio[0] = 0x4000;
        g_stIspAlgoInputHnd[u32Val2].iq.nPreHDRRatio[1] = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nCurHDRRatio[0] = 0x4000;
        g_stIspAlgoInputHnd[u32Val2].iq.tIQDebug = &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqDbg;
        g_stIspAlgoInputHnd[u32Val2].iq.pHdrStats = (ISP_HDR_STATS *)0;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCMUpdate = MS_FALSE;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[0] = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[4] = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[8] = 0x400;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[1] = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[2] = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[3] = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[5] = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[6] = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.nMultiLS_CaliCCM[7] = 0;
        g_stIspAlgoInputHnd[u32Val2].iq.pNE0 = &pIspChData->IqNE0;
        g_stIspAlgoInputHnd[u32Val2].iq.pDefog = &pIspChData->Defog;
        g_stIspAlgoInputHnd[u32Val2].iq.pHDRDyn = &pIspChData->stIspIqHdr;
        bVal = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid, pIspChData);
        if ((bVal == 0) || (!(pIspChData->_uIspCtrlFlag & 2)))
        {
            bVal = COMMON_ISP_IsRgbIrType((pIspChData->_stIspCfgAttr).eSnrRgbIrId);
            if (bVal == 0)
            {
                g_stIspAlgoInputHnd[u32Val2].iq.nMode = IQ_MODE_NORMAL;
            }
            else
            {
                g_stIspAlgoInputHnd[u32Val2].iq.nMode = IQ_MODE_RGBIR;
            }
        }
        else
        {
            g_stIspAlgoInputHnd[u32Val2].iq.nMode = IQ_MODE_YUV;
        }
        u32Val = pIspChData->_uIspIqActIndex;
        handle = pIspChData->tIq[u32Val].hIq;
        if (handle == (iq_handle_t *)0)
        {
            stIqCfgHandle = IqInit(pIspChData->_pIsp3aCfgBufHnd, &g_stIspAlgoInputHnd[u32Val2].iq,
                                   &pIspChData->tIq[u32Val].tIqOutput);
            pIspChData->tIq[u32Val].hIq = stIqCfgHandle;
        }
        else
        {
            handle->IqInput = &g_stIspAlgoInputHnd[u32Val2].iq;
            hal_IQ_InitParameters(handle);
        }
    }
    return;
}


void LIBCAMERA_CameraIspAlgo3aIqDeInit(CommonIspChData_t *pIspChData)
{
    u32 u32Val;
    u32 u32Val2;

    if (pIspChData == (CommonIspChData_t *)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ch data:NULL\n", __FUNCTION__);
            return;
        }
    }
    else
    {
        DrvAeRelease((pIspChData->tAe).hAe);
        (pIspChData->tAe).hAe = (AeHandle)0;
        DrvAwbRelease((pIspChData->tAwb).hAwb);
        (pIspChData->tAwb).hAwb = (AwbHandle)0;
        pIspChData->_uIspIqActIndex = 0;
        pIspChData->_uIspIqPerFrameActIndex = 0;
        IqRelease(pIspChData->tIq[0].hIq);
        u32Val2 = pIspChData->_uIspIqActIndex;
        pIspChData->tIq[u32Val2].hIq = (IqCfgHandle)0;
        while (u32Val2 + 1 < 3)
        {
            pIspChData->tIq[u32Val2 + 1].hIq = (IqCfgHandle)0;
            u32Val2++;
        }
    }
    return;
}















void LIBCAMERA_CameraIspAlgoSnrEarlyInitParam(MasterEarlyInitParam_t *pstEarlyInitParam, CommonIspChData_t *pIspChData)
{
}

void LIBCAMERA_CameraIspAlgoDoAe(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats)
{
    MS_U32 nDevId = pIspChData->_uIspDevId;

    g_stIspAlgoInputHnd[nDevId].ae.AvgBlkX = pIspChData->_stIspCfgAttr.tAeWin.u2BlkNum_x;
    g_stIspAlgoInputHnd[nDevId].ae.AvgBlkY = pIspChData->_stIspCfgAttr.tAeWin.u2BlkNum_y;
    g_stIspAlgoInputHnd[nDevId].ae.FNx10 = pIspChData->tAe.tAeOutput.FNx10;
    g_stIspAlgoInputHnd[nDevId].ae.PreCurYx10 = pIspChData->tAe.tAeOutput.CurYx10;
    g_stIspAlgoInputHnd[nDevId].ae.Shutter = pIspChData->tAe.tAeOutput.Shutter;
    g_stIspAlgoInputHnd[nDevId].ae.SensorGain = pIspChData->tAe.tAeOutput.SensorGain;
    g_stIspAlgoInputHnd[nDevId].ae.IspGain = pIspChData->tAe.tAeOutput.IspGain;
    g_stIspAlgoInputHnd[nDevId].ae.ShutterHDR = pIspChData->tAe.tAeOutput.ShutterHDR;
    g_stIspAlgoInputHnd[nDevId].ae.SensorGainHDR = pIspChData->tAe.tAeOutput.SensorGainHDR;
    g_stIspAlgoInputHnd[nDevId].ae.IspGainHDR = pIspChData->tAe.tAeOutput.IspGainHDR;
    LIBCAMERA_CameraIspAlgoGetAeHdrMode(&g_stIspAlgoInputHnd[nDevId].ae.HDRMode);
    g_stIspAlgoInputHnd[nDevId].ae.Size = 0x78;
    g_stIspAlgoInputHnd[nDevId].ae.avgs = ptStats ? ptStats->pAE0 : NULL;
    g_stIspAlgoInputHnd[nDevId].ae.avgs1 = NULL;
    g_stIspAlgoInputHnd[nDevId].ae.hist1 = ptStats ? ptStats->pHisto0 : NULL;
    g_stIspAlgoInputHnd[nDevId].ae.hist2 = NULL;
    g_stIspAlgoInputHnd[nDevId].ae.histIR = ptStats ? ptStats->pRGBIR : NULL;
    g_stIspAlgoInputHnd[nDevId].ae.tAEDebug = &pIspChData->tAe.tAeDbg;
    g_stIspAlgoInputHnd[nDevId].ae.hist1_short = NULL;
    g_stIspAlgoInputHnd[nDevId].ae.hist2_short = NULL;
}





void LIBCAMERA_CameraIspAlgoRefreshIqGainData(CommonIspChData_t *pIspChData)
{
    u32 u32Val;
    u32 u32Val2;
    MS_U32 stMSU32;

    if (pIspChData == (CommonIspChData_t *)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ch data:NULL\n", __FUNCTION__);
            return;
        }
    }
    else
    {
        stMSU32 = (pIspChData->tAe).tAeOutput.IspGain;
        u32Val2 = pIspChData->_uIspIqActIndex;
        if (pIspChData->tIq[u32Val2].tIqOutput.nISPPosition == 0x01)
        {
            pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.isp_gain_p0 = 0x400;
            pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.isp_gain_post = stMSU32;
        }
        else
        {
            pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.isp_gain_p0 = stMSU32;
            pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.isp_gain_post = 0x400;
        }
        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.isp_gain_p1 = 0x400;
    }
    return;
}

void LIBCAMERA_CameraIspSensorShutterGainCompensation(u32 nVifCh, CommonIspChData_t *pIspChData)
{
    MI_U32 stU32;
    MI_U32 stU322;
    MS_U32 stMSU32;
    int s32Val;
    MI_U32 stU323;
    u32 u32Val;
    u32 u32Val2;
    MS_U32 stMSU322;
    MS_U32 stMSU323;
    MS_U32 stMSU324;
    MI_U32 stU324;

    stMSU322 = (pIspChData->tAe).tAeOutput.ShutterHDR;
    stMSU323 = (pIspChData->tAe).tAeOutput.SensorGainHDR;
    u32Val2 = (pIspChData->tAe).tAeOutput.IspGain;
    u32Val = (pIspChData->tAe).tAeOutput.IspGainHDR;
    stU32 = (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryGain)(nVifCh, (pIspChData->tAe).tAeOutput.SensorGain);
    stU322 = (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_TryShutter)(nVifCh, (pIspChData->tAe).tAeOutput.Shutter);
    stMSU324 = (pIspChData->tAe).tAeOutput.ShutterHDR;
    stMSU32 = (pIspChData->tAe).tAeOutput.SensorGainHDR;
    if ((stMSU32 != stMSU323) || (stMSU324 != stMSU322))
    {
        s32Val = ((u32Val * stMSU32) / (stMSU323));
        u32Val = ((stMSU324 * s32Val) / (stMSU322));
    }
    stU324 = (pIspChData->tAe).tAeOutput.Shutter;
    stU323 = (pIspChData->tAe).tAeOutput.SensorGain;
    if ((stU323 != stU32) || (stU322 != stU324))
    {
        s32Val = ((u32Val2 * stU323) / (stU32));
        u32Val2 = ((stU324 * s32Val) / (stU322));
    }
    (pIspChData->tAe).tAeOutput.SensorGain = stU32;
    (pIspChData->tAe).tAeOutput.SensorGainHDR = stMSU323;
    if (u32Val2 < 0x400)
    {
        u32Val2 = 0x400;
    }
    (pIspChData->tAe).tAeOutput.Shutter = stU322;
    if (u32Val < 0x400)
    {
        u32Val = 0x400;
    }
    (pIspChData->tAe).tAeOutput.ShutterHDR = stMSU322;
    (pIspChData->tAe).tAeOutput.IspGain = u32Val2;
    (pIspChData->tAe).tAeOutput.IspGainHDR = u32Val;
    return;
}

IspMidWorkResult_e LIBCAMERA_IspWqAddIqShadow(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, u32 nCameraShadowGroup)
{
    u8 u8Val;
    IspMidWorkResult_e stIspMidWorkResulte;
    IspMidWorkParam_t stIspMidWorkParam;

    stIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
    stIspMidWorkParam.RdmaParam_t.uBufSize = nCameraShadowGroup;
    stIspMidWorkParam.SensorParam_t.uGain = pIspChData->_uIspIqActIndex;
    stIspMidWorkParam.SensorParam_t.uShutter = pIspChData->_uIspIqPerFrameActIndex;
    stIspMidWorkParam.SensorParam_t.uCH = nSerialCh;
    if (nCameraShadowGroup == 1)
    {
        u8Val = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
        stIspMidWorkResulte = IspMidWorkAdd(&pIspChData->_stIspIqWQ, uFrameID + u32IspShadowFrmCntDiff,
                                            LIBCAMERA_IspWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &stIspMidWorkParam, "IqSG0FS", (u32)u8Val | u32IspShadowFrmCntDiff << 0x10);
    }
    else
    {
        stIspMidWorkResulte = ISPMID_WORK_OK;
    }
    return stIspMidWorkResulte;
}

IspMidWorkResult_e LIBCAMERA_IspWqAddDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup)
{
    u8 u8Val;
    IspMidWorkResult_e stIspMidWorkResulte;
    u32 u32Val;
    IspMidWorkParam_t stIspMidWorkParam;

    if ((pIspChData == (CommonIspChData_t *)0) || (pIspChData->_bIspChnEn == 0))
    {
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nSerialCh);
        stIspMidWorkResulte = ISPMID_WORK_FAIL;
    }
    else if ((pIspChData->IqNE0).dummy2 == 0xdb)
    {
        stIspMidWorkResulte = ISPMID_WORK_OK;
    }
    else
    {
        u8Val = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
        u32Val = pIspChData->_uIspIqActIndex;
        stIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
        stIspMidWorkParam.SensorParam_t.uGain = nCameraShadowGroup;
        stIspMidWorkParam.SensorParam_t.uCH = nSerialCh;
        CamOsMemcpy(stIspMidWorkParam.IspParam_t.data, &pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.wbg,
                    0x2c);
        CamOsMemcpy(stIspMidWorkParam.IspParam_t.data + 0x2c,
                    &pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.isp_gain_p0, 4);
        CamOsMemcpy(stIspMidWorkParam.IspParam_t.data + 0x30,
                    &pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.isp_gain_p1, 4);
        CamOsMemcpy(stIspMidWorkParam.IspParam_t.data + 0x34,
                    &pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.isp_gain_post, 4);
        stIspMidWorkResulte = IspMidWorkAdd(&pIspChData->_stIspIqWQ, uFrameID + u32Dgain_Frm_Cnt_Diff,
                                            LIBCAMERA_IspWqApplyDGain, ISPMID_WORK_PARAM_TYPE_3A, &stIspMidWorkParam, "DGain",
                                            (u32)u8Val | u32Dgain_Frm_Cnt_Diff << 0x10);
    }
    return stIspMidWorkResulte;
}

IspMidWorkResult_e LIBCAMERA_IspWqAddSensorShutterGain(u32 nVifCh, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff)
{
    u8 u8Val;
    u32 u32Val;
    IspMidWorkResult_e stIspMidWorkResulte;
    IspMidWorkResult_e stIspMidWorkResulte2;
    MS_U32 stMSU32;
    MS_U32 stMSU322;
    char cVals[30];
    char cVals2[30];
    IspMidWorkParam_t stIspMidWorkParam;

    if ((pIspChData == (CommonIspChData_t *)0) || (pIspChData->_bIspChnEn == 0))
    {
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            CamOsPrintf(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nVifCh);
        }
        stIspMidWorkResulte = ISPMID_WORK_FAIL;
    }
    else
    {
        u8Val = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
        stMSU32 = (pIspChData->tAe).tAeOutput.SensorGain;
        stMSU322 = (pIspChData->tAe).tAeOutput.Shutter;
        CamOsMemcpy(cVals, "Shutter", 8);
        CamOsMemcpy(cVals2, "Gain", 5);
        stIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
        stIspMidWorkParam.SensorParam_t.uCH = nVifCh;
        stIspMidWorkParam.SensorParam_t.uGain = stMSU32;
        stIspMidWorkParam.SensorParam_t.uShutter = stMSU322;
        stIspMidWorkResulte = IspMidWorkAdd(&pIspChData->_stIspIqWQ, uFrameID + u32Shutter_Frm_Cnt_Diff,
                                            LIBCAMERA_IspWqApplySensorShutter, ISPMID_WORK_PARAM_TYPE_SENSOR, &stIspMidWorkParam,
                                            cVals, (u32)u8Val | u32Shutter_Frm_Cnt_Diff << 0x10);
        stIspMidWorkResulte2 = IspMidWorkAdd(&pIspChData->_stIspIqWQ, uFrameID + u32Gain_Frm_Cnt_Diff,
                                             LIBCAMERA_IspWqApplySensorGain, ISPMID_WORK_PARAM_TYPE_SENSOR, &stIspMidWorkParam,
                                             cVals2, (u32)u8Val | u32Gain_Frm_Cnt_Diff << 0x10);
        if (stIspMidWorkResulte == ISPMID_WORK_OK && stIspMidWorkResulte2 == ISPMID_WORK_OK)
        {
            stIspMidWorkResulte = ISPMID_WORK_OK;
        }
        else
        {
            stIspMidWorkResulte = ISPMID_WORK_FAIL;
        }
    }
    return stIspMidWorkResulte;
}

void LIBCAMERA_IspWqAddAeOutputParam(u32 nChSerialNum, CommonIspChData_t *pIspChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff)
{
    u8 u8Val;
    u32 u32Val;
    u32 u32Val2;
    IspMidWorkParam_t stIspMidWorkParam;

    if (nChSerialNum < 0x20)
    {
        if ((pIspChData != (CommonIspChData_t *)0) && (pIspChData->_bIspChnEn != 0))
        {
            u8Val = LIBCAMERA_IspMidIsFrameMode(pIspChData->_eIspRunMode);
            stIspMidWorkParam.SensorParam_t.nDevId = pIspChData->_uIspDevId;
            stIspMidWorkParam.SensorParam_t.uGain = (pIspChData->tAe).tAeOutput.Shutter;
            stIspMidWorkParam.SensorParam_t.uShutter = (pIspChData->tAe).tAeOutput.SensorGain;
            stIspMidWorkParam.RdmaParam_t.uBufSize = (pIspChData->tAe).tAeOutput.IspGain;
            stIspMidWorkParam.AeOutputParam_t.ShutterHDR = (pIspChData->tAe).tAeOutput.ShutterHDR;
            stIspMidWorkParam.AeOutputParam_t.SensorGainHDR = (pIspChData->tAe).tAeOutput.SensorGainHDR;
            stIspMidWorkParam.AeOutputParam_t.IspGainHDR = (pIspChData->tAe).tAeOutput.IspGainHDR;
            stIspMidWorkParam.AeOutputParam_t.CurYx10 = (pIspChData->tAe).tAeOutput.CurYx10;
            stIspMidWorkParam.AeOutputParam_t.AvgYx10 = (pIspChData->tAe).tAeOutput.AvgYx10;
            stIspMidWorkParam.AeOutputParam_t.FNx10 = (pIspChData->tAe).tAeOutput.FNx10;
            stIspMidWorkParam.AeOutputParam_t.DebandFPS = (pIspChData->tAe).tAeOutput.DebandFPS;
            stIspMidWorkParam.SensorParam_t.uCH = nChSerialNum;
            IspMidWorkAdd(&pIspChData->_stIspIqWQ, uFrameID + u32IspAeOutputParamFrameDiff,
                          LIBCAMERA_IspWqApplyAeOutputParam, ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, &stIspMidWorkParam,
                          "AeOutParam", (u32)u8Val | u32IspAeOutputParamFrameDiff << 0x10);
            goto next;
        }
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
            goto next;
        u32Val2 = 0xb9e;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
            goto next;
        u32Val2 = 0xb98;
    }
    CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, u32Val2);
next:
    return;
}

void LIBCAMERA_IspWqApplyIqShadow(void *pParam, u32 nIqGroup)
{
    if ((g_stCommonIspDev[*(int *)pParam]._pIspChDatas[*(u32 *)((int)pParam + 4)] !=
         (CommonIspChData_t *)0) &&
        (g_stCommonIspDev[*(int *)pParam]._pIspChDatas[*(u32 *)((int)pParam + 4)]->_bIspChnEn != 0))
    {
        LIBCAMERA_CameraIspApplyIq(g_stCommonIspDev + *(int *)pParam, *(u32 *)((int)pParam + 4),
                                   *(u32 *)((int)pParam + 0x10), *(u32 *)((int)pParam + 8), *(u32 *)((int)pParam + 12));
    }
    return;
}

int LIBCAMERA_CameraIspApplyLastDGain(u32 nSerialCh, CommonIspChData_t *pIspChData, u32 nIqGroup)
{
    u8 u8Val;
    int s32Val;
    DRV_ISP_HANDLE handle;
    u32 u32gain_p0;
    u32 u32Val;
    u32 u32gain_p1;
    u32 u32gain_post;
    u32 nGainGroup;

    if ((pIspChData == (CommonIspChData_t *)0) || (pIspChData->_bIspChnEn == 0))
    {
        u32Val = nSerialCh;
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nSerialCh);
    next:
        s32Val = -1;
    }
    else
    {
        if ((pIspChData->IqNE0).dummy2 != 0xdb)
        {
            u32Val = pIspChData->_uIspIqActIndex;
            handle = DRV_ISP_GetHandle(pIspChData->_uIspDevId);
            if (handle == (DRV_ISP_HANDLE)0)
                goto next;
            pIspChData->nIspApplyDgainResult = 0;
            pIspChData->u32ApplyDGainCnt = pIspChData->u32ApplyDGainCnt + 1;
            u32gain_p1 = pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.isp_gain_p0;
            u32gain_post = pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.isp_gain_p1;
            nGainGroup = pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.isp_gain_post;
            u8Val = LIBCAMERA_IspMidIsPost3dnr(pIspChData->_eIspRunMode, (pIspChData->stHdrCfg).eHDRMode);
            if (u8Val == 0)
            {
                u32gain_p0 = u32gain_p1;
                u32gain_p1 = 0;
            }
            else
            {
                u32gain_p0 = 0;
            }
            DRV_ISP_ApplyDGain(handle, &pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.wbg, u32gain_p0,
                               u32gain_p1, u32gain_post, nGainGroup, 10);
        }
        s32Val = 0;
    }
    return s32Val;
}



void LIBCAMERA_IspWqApplySensorShutter(void *pParam, u32 nIqGroup)
{
    if (!(g_nIspDbgSkipFuncFlag & 1))
    {
        (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetUs)(*(MI_U32 *)((int)pParam + 4), *(MI_U32 *)((int)pParam + 12));
        return;
    }
    return;
}

void LIBCAMERA_IspWqApplySensorGain(void *pParam, u32 nIqGroup)
{
    if (!(g_nIspDbgSkipFuncFlag & 1))
    {
        (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetGain)(*(MI_U32 *)((int)pParam + 4), *(MI_U32 *)((int)pParam + 8));
        return;
    }
    return;
}

void LIBCAMERA_IspWqApplyAeOutputParam(void *pParam, u32 nIqGroup)
{
    u32 u32Val;
    u32 u32Val2;
    CommonIspChData_t *pVal;

    if (*(u32 *)((int)pParam + 4) < 0x20)
    {
        pVal = g_stCommonIspDev[*(int *)pParam]._pIspChDatas[*(u32 *)((int)pParam + 4)];
        if ((pVal == (CommonIspChData_t *)0) || (pVal->_bIspChnEn == 0))
        {
            u32Val = IspLogGetEn();
            if (u32Val & 2)
            {
                u32Val2 = 0xb6a;
                goto next;
            }
        }
        else
        {
            (pVal->tAe).tAeOutput.Shutter = *(MS_U32 *)((int)pParam + 8);
            (pVal->tAe).tAeOutput.SensorGain = *(MS_U32 *)((int)pParam + 12);
            (pVal->tAe).tAeOutput.IspGain = *(MS_U32 *)((int)pParam + 0x10);
            (pVal->tAe).tAeOutput.ShutterHDR = *(MS_U32 *)((int)pParam + 0x14);
            (pVal->tAe).tAeOutput.SensorGainHDR = *(MS_U32 *)((int)pParam + 0x18);
            (pVal->tAe).tAeOutput.IspGainHDR = *(MS_U32 *)((int)pParam + 0x1c);
            (pVal->tAe).tAeOutput.CurYx10 = *(MS_U32 *)((int)pParam + 0x20);
            (pVal->tAe).tAeOutput.AvgYx10 = *(MS_U32 *)((int)pParam + 0x24);
            (pVal->tAe).tAeOutput.FNx10 = *(MS_U16 *)((int)pParam + 0x28);
            (pVal->tAe).tAeOutput.DebandFPS = *(MS_U32 *)((int)pParam + 0x2c);
        }
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            u32Val2 = 0xb63;
        next:
            CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, u32Val2);
            return;
        }
    }
    return;
}

void LIBCAMERA_IspSensorAeNotify(u32 nVifCh, CommonIspChData_t *pIspChData, SensorNotifyType_e eNofityFrameType)
{
    u32 u32Val;

    if ((pIspChData == (CommonIspChData_t *)0) || (pIspChData->_bIspChnEn == 0))
    {
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            CamOsPrintf(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nVifCh);
            return;
        }
    }
    else if (!(g_nIspDbgSkipFuncFlag & 1))
    {
        (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify)(nVifCh, eNofityFrameType);
        return;
    }
    return;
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

int LIBCAMERA_CameraIspRawFetchConfig(u32 nDevId, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    ss_miu_addr_t raw_addr;
    void *nChannel;
    DRV_ISP_HANDLE handle;
    int s32Val;
    u32 u32Val;
    MS_BOOL bEn;
    u32 u32Val2;
    MS_BOOL bVal;
    void *pVal;
    EXTRDMA_PATH stEXTRDMAPATH;
    IspRdmaCfg_t stIspRdmaCfg;

    handle = DRV_ISP_GetHandle(nDevId);
    pVal = (void *)0;
    memset(&stIspRdmaCfg, 0, 0x4c);
    stEXTRDMAPATH = ISP_RDMA_SEG_DISABLE;
    if ((handle == (DRV_ISP_HANDLE)0) || (ptRawFetchCfg == (CameraRawFetchCfg_t *)0))
    {
        return -1;
    }
    CamOsMemset(&stIspRdmaCfg, 0, 0x4c);
    s32Val = LIBCAMERA_CameraIspRawFetchGetPathByNode(eRawFetchNode, (u32 *)&pVal, &stEXTRDMAPATH);
    if (s32Val == -1)
    {
        return -1;
    }
    stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
    switch (ptRawFetchCfg->ePixelFmt)
    {
    case eCameraPixelFmtDomain_Bayer8BPP:
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_8;
        goto next2;
    case eCameraPixelFmtDomain_Bayer10BPP:
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_10;
        goto next2;
    case eCameraPixelFmtDomain_Bayer12BPP:
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_12;
        break;
    case eCameraPixelFmtDomain_YUYV:
    case eCameraPixelFmtDomain_NV12:
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
        if ((ptRawFetchCfg->tY2bCfg).bY2bEnable != 0)
            goto next2;
        stIspRdmaCfg.eColorSpace = ISP_COLOR_SPACE_YUV;
        goto next3;
    case eCameraPixelFmtDomain_BayerFbc12:
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
        break;
    case eCameraPixelFmtDomain_Bayer16BPP_Mode2:
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_16_MODE2;
        break;
    case eCameraPixelFmtDomain_ARGB8888:
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_ARGB8888;
        goto next;
    case eCameraPixelFmtDomain_RGB101010:
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_ARGB101010;
    next:
        stIspRdmaCfg.eColorSpace = ISP_COLOR_SPACE_YUV;
        goto next3;
    }
next2:
    stIspRdmaCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
next3:
    DRV_ISP_ModulePrepare(handle, E_ISP_MODULE_RDMA, pVal);
    if (stEXTRDMAPATH != ISP_RDMA_SEG_DISABLE)
        goto next5;
    if (((ptRawFetchCfg->nIsRawFetchRingMode == 0) || (ptRawFetchCfg->nIsRawFetchAutoMode == 0)) ||
        (1 < stIspRdmaCfg.eIspDataPrecision - ISP_DATAPRECISION_10))
    {
        if (stIspRdmaCfg.eIspDataPrecision == ISP_DATAPRECISION_FBC_12)
            goto next4;
        bEn = 0;
    }
    else
    {
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
    next4:
        DRV_ISP_DMA_DmaFbdFrameWidth(handle, (u32)pVal, ptRawFetchCfg->nWidth - ptRawFetchCfg->nStartX);
        bEn = 0x01;
    }
    DRV_ISP_DMA_DmaFbdEnable(handle, (u32)pVal, bEn);
next5:
    switch (ptRawFetchCfg->eBayerID)
    {
    case eCamerBayerID_RG:
    case eCameraRGBIRID_R0:
        stIspRdmaCfg.eBayerId = BAYER_RG;
        break;
    case eCamerBayerID_GR:
        stIspRdmaCfg.eBayerId = BAYER_GR;
        break;
    case eCamerBayerID_BG:
        stIspRdmaCfg.eBayerId = BAYER_BG;
        break;
    default:
        stIspRdmaCfg.eBayerId = BAYER_GB;
    }
    stIspRdmaCfg.eYuvOrder =
        (YUV_ORDER)((ptRawFetchCfg->eYuvOrder & ~E_CAMERA_YUV422_YVYU) == E_CAMERA_YUV422_YUYV);
    stIspRdmaCfg.tPipeExtCfg.nWdmaGenVsyncLineToRdma = 4;
    bVal = ptRawFetchCfg->eHdrType == eCameraHDRType_VC;
    stIspRdmaCfg.tPipeExtCfg.nRdmaAutoTriggerModeSelect = (u32)bVal;
    stIspRdmaCfg.tPipeExtCfg.nRdmaVsyncFromLineOrExt = (u32)!bVal;
    if ((ptRawFetchCfg->tY2bCfg).bY2bEnable != 0)
    {
        stIspRdmaCfg.tY2bCfg.bY2bEnable = (ptRawFetchCfg->tY2bCfg).bY2bEnable;
        stIspRdmaCfg.tY2bCfg.bDiEnable = (ptRawFetchCfg->tY2bCfg).bDiEnable;
        stIspRdmaCfg.tY2bCfg.bSwapYC = (ptRawFetchCfg->tY2bCfg).bSwapYC;
        stIspRdmaCfg.tY2bCfg.bSwapUV = (ptRawFetchCfg->tY2bCfg).bSwapUV;
        stIspRdmaCfg.tY2bCfg.eMode = (ptRawFetchCfg->tY2bCfg).eMode;
    }
    stIspRdmaCfg.eCompressMode = ptRawFetchCfg->eCompressMode;
    if (stIspRdmaCfg.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_CE_6;
    }
    else if (stIspRdmaCfg.eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
    {
        stIspRdmaCfg.eIspDataPrecision = ISP_DATAPRECISION_48;
    }
    stIspRdmaCfg.eCrcMode = ptRawFetchCfg->eCrcMode;
    DRV_ISP_RdmaGetMiuReqParam(ptRawFetchCfg->nWidth, ptRawFetchCfg->nHeight, &stIspRdmaCfg.u8MiuReqThrd,
                               &stIspRdmaCfg.u8MiuReqMax);
    if (((ptRawFetchCfg->nPitch != 0) && (ptRawFetchCfg->nWidth != 0)) &&
        (ptRawFetchCfg->nHeight != 0))
    {
        stIspRdmaCfg.u32StartX = ptRawFetchCfg->nStartX;
        stIspRdmaCfg.nIsHeadTail = 1;
        stIspRdmaCfg.nIsRawFetchAutoMode = ptRawFetchCfg->nIsRawFetchAutoMode;
        stIspRdmaCfg.nIsRawFetchRingMode = ptRawFetchCfg->nIsRawFetchRingMode;
        stIspRdmaCfg.u32Width = ptRawFetchCfg->nWidth;
        stIspRdmaCfg.u32Height = ptRawFetchCfg->nHeight;
        stIspRdmaCfg.u32Pitch = ptRawFetchCfg->nPitch;
        s32Val = DRV_ISP_DMA_IsSegExtDma();
        if ((s32Val == 0) || (stEXTRDMAPATH == ISP_RDMA_SEG_DISABLE))
        {
            DRV_ISP_DMA_RawFetchPipeConfig(handle, (u32)pVal, &stIspRdmaCfg);
        }
        else
        {
            DRV_ISP_DMA_SegExtRdmaConfig(handle, stEXTRDMAPATH, &stIspRdmaCfg);
            DRV_ISP_DMA_SegExtRdmaRawFetchBaseAddr(handle, stEXTRDMAPATH, ptRawFetchCfg->nPhysAddr);
        }
    }
    nChannel = pVal;
    u32Val2 = (u32)ptRawFetchCfg->nPhysAddr;
    s32Val = *(int *)((int)&ptRawFetchCfg->nPhysAddr + 4);
    raw_addr = ptRawFetchCfg->nPhysAddr;
    if ((u32Val2 != 0 || s32Val != 0) && (stEXTRDMAPATH == ISP_RDMA_SEG_DISABLE))
    {
        u32Val = LIBCAMERA_MODULE_GetMiuSelBoundry();
        DRV_ISP_DMA_RdmaMiuSel(handle, (u32)nChannel, (u16)(s32Val != 0 || u32Val <= u32Val2));
        DRV_ISP_DMA_RdmaSetFrameIndexMode(handle, (u32)pVal, 0);
        DRV_ISP_DMA_DmaFetchRingBufferEnable(handle, (u32)pVal, 0);
        DRV_ISP_DMA_RawFetchPipeUpdateAddr(handle, (u32)pVal, raw_addr);
        DRV_ISP_DMA_RawFetchPipeEnable(handle, (u32)pVal);
    }
    DRV_ISP_ModuleConfirm(handle, E_ISP_MODULE_RDMA, pVal);
    return 0;
}





int LIBCAMERA_CameraIspRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    u32 u32Val;
    char *szFmt;
    int s32Val;
    u32 u32Val2;

    if ((nDevId == 0) && (nSerialCh < 0x20))
    {
        if ((g_stCommonIspDev[0]._pIspChDatas[nSerialCh] != (CommonIspChData_t *)0) &&
            (g_stCommonIspDev[0]._pIspChDatas[nSerialCh]->_bIspChnEn != 0))
        {
            s32Val = LIBCAMERA_CameraIspRawFetchConfig(0, eRawFetchNode, ptRawFetchCfg);
            return s32Val;
        }
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return -1;
        }
        u32Val2 = 0xd38;
        szFmt = "[%s, #%d] NULL!\n";
    }
    else
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return -1;
        }
        u32Val2 = 0xd30;
        szFmt = "[%s, #%d] error!\n";
    }
    CamOsPrintf(szFmt, __FUNCTION__, u32Val2);
    return -1;
}

int LIBCAMERA_CameraIspRawFetchTrigger(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode)
{
    DRV_ISP_HANDLE handle;
    u32 u32Val;
    char *szFmt;
    int s32Val;
    u32 u32Val2;
    u32 u32Val3;
    EXTRDMA_PATH stEXTRDMAPATH;
    CameraRawFetchNode_e stCameraRawFetchNodee;

    u32Val3 = nDevId;
    stEXTRDMAPATH = nSerialCh;
    stCameraRawFetchNodee = eRawFetchNode;
    handle = DRV_ISP_GetHandle(nDevId);
    u32Val3 = 0;
    stEXTRDMAPATH = ISP_RDMA_SEG_DISABLE;
    if ((nDevId == 0) && (nSerialCh < 0x20))
    {
        if ((g_stCommonIspDev[0]._pIspChDatas[nSerialCh] != (CommonIspChData_t *)0) &&
            (g_stCommonIspDev[0]._pIspChDatas[nSerialCh]->_bIspChnEn != 0))
        {
            if (handle == (DRV_ISP_HANDLE)0)
            {
                return -1;
            }
            s32Val = LIBCAMERA_CameraIspRawFetchGetPathByNode(eRawFetchNode, &u32Val3, &stEXTRDMAPATH);
            if (s32Val == -1)
            {
                return -1;
            }
            s32Val = DRV_ISP_DMA_RawFetchPipeTrigger(handle, u32Val3);
            return s32Val;
        }
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return -1;
        }
        u32Val2 = 0xd7c;
        szFmt = "[%s, #%d] NULL!\n";
    }
    else
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return -1;
        }
        u32Val2 = 0xd74;
        szFmt = "[%s, #%d] error!\n";
    }
    CamOsPrintf(szFmt, __FUNCTION__, u32Val2);
    return -1;
}

int LIBCAMERA_CameraIspRawStoreConfig(u32 nDevId, CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    ss_miu_addr_t raw_addr;
    DRV_ISP_HANDLE handle;
    u32 u32Val;
    MS_BOOL bEn;
    u32 u32Val2;
    void *pData;
    int s32Val;
    IspWdmaCfg_t stIspWdmaCfg;

    handle = DRV_ISP_GetHandle(nDevId);
    memset(&stIspWdmaCfg, 0, 0x18);
    if ((handle == (DRV_ISP_HANDLE)0) || (ptRawStoreCfg == (CameraRawStoreCfg_t *)0))
    {
    next:
        return -1;
    }
    switch (eRawStoreNode)
    {
    case eRawStoreNode_P0HEAD:
    case eRawStoreNode_P1HEAD:
        stIspWdmaCfg.nIsHeadTail = 1;
        pData = (void *)eRawStoreNode;
        break;
    case eRawStoreNode_P0TAIL:
        pData = (void *)0;
        break;
    case eRawStoreNode_P1TAIL:
        pData = (void *)1;
        break;
    default:
        goto next;
    case eRawStoreNode_WDMA_PIPE:
        stIspWdmaCfg.nIsHeadTail = 1;
        pData = (void *)ptRawStoreCfg->nWdmaPipeId;
    }
    switch (ptRawStoreCfg->ePixelFmt)
    {
    case eCameraPixelFmtDomain_Bayer8BPP:
        u32Val2 = 0;
        break;
    case eCameraPixelFmtDomain_Bayer10BPP:
        u32Val2 = 1;
        break;
    case eCameraPixelFmtDomain_Bayer12BPP:
        u32Val2 = 2;
        break;
    default:
        u32Val2 = 4;
        break;
    case eCameraPixelFmtDomain_BayerFbc12:
        u32Val2 = 10;
    }
    ptRawStoreCfg->eIspDataPrecision = u32Val2;
    DRV_ISP_ModulePrepare(handle, E_ISP_MODULE_WDMA, pData);
    if (((ptRawStoreCfg->nIsRawStoreRingMode == 0) || (ptRawStoreCfg->nIsRawStoreAutoMode == 0)) ||
        (1 < ptRawStoreCfg->eIspDataPrecision - 1))
    {
        if (ptRawStoreCfg->eIspDataPrecision != 10)
        {
            bEn = 0;
            goto next2;
        }
    }
    else
    {
        ptRawStoreCfg->eIspDataPrecision = 10;
    }
    bEn = 0x01;
next2:
    DRV_ISP_DMA_DmaFbcEnable(handle, (u32)pData, bEn);
    DRV_ISP_WdmaGetMiuReqParam((u16)eRawStoreNode, (u16)ptRawStoreCfg->nIsRawStoreRingMode,
                               (u16)ptRawStoreCfg->nIsRawStoreAutoMode, &stIspWdmaCfg.u8MiuReqThrd, &stIspWdmaCfg.u8MiuReqMax);
    if (((ptRawStoreCfg->nPitch[0] != 0) && (ptRawStoreCfg->nWidth != 0)) &&
        (ptRawStoreCfg->nHeight != 0))
    {
        stIspWdmaCfg.eIspDataPrecision = ptRawStoreCfg->eIspDataPrecision;
        stIspWdmaCfg.nIsRawStoreAutoMode = ptRawStoreCfg->nIsRawStoreAutoMode;
        stIspWdmaCfg.u32Width = ptRawStoreCfg->nWidth;
        stIspWdmaCfg.u32Height = ptRawStoreCfg->nHeight;
        DRV_ISP_DMA_RawStorePipeConfig(handle, (u32)pData, &stIspWdmaCfg);
    }
    u32Val2 = (u32)ptRawStoreCfg->nPhysAddr[0];
    s32Val = *(int *)((int)ptRawStoreCfg->nPhysAddr + 4);
    raw_addr = ptRawStoreCfg->nPhysAddr[0];
    if (u32Val2 != 0 || s32Val != 0)
    {
        u32Val = LIBCAMERA_MODULE_GetMiuSelBoundry();
        DRV_ISP_DMA_WdmaMiuSel(handle, (u32)pData, (u16)(s32Val != 0 || u32Val <= u32Val2));
        DRV_ISP_DMA_WdmaSetFrameIndexMode(handle, (u32)pData, 0);
        DRV_ISP_DMA_DmaRingBufferEnable(handle, (u32)pData, 0);
        DRV_ISP_DMA_RawStorePipeUpdateAddr(handle, (u32)pData, raw_addr);
        DRV_ISP_DMA_RawStorePipeEnable(handle, (u32)pData);
    }
    DRV_ISP_ModuleConfirm(handle, E_ISP_MODULE_WDMA, pData);
    return 0;
}

s32 LIBCAMERA_CameraIspImageStoreGetCounter(u32 nDevId, u32 nChannel, MS_U32 *data)
{
    u32 u32Val;
    u32 u32Val2;
    CommonIspChData_t *pVal;

    if (nChannel < 0x20)
    {
        pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nChannel];
        if ((pVal != (CommonIspChData_t *)0) && (pVal->_bIspChnEn != 0))
        {
            *data = pVal->nIspImageStoreCounter & 0x7fffffff;
            return 0;
        }
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return -1;
        }
        u32Val2 = 0x1003;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return -1;
        }
        u32Val2 = 0xffb;
    }
    CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, u32Val2);
    return -1;
}

void LIBCAMERA_CameraIspImageStoreLineCntHitProc(void *pData, void *pParam)
{
    int s32Val;

    CamOsMutexLock(&g_stCommonIspDev[*(int *)pData].stIspMutexLock);
    if ((pData == (void *)0) || (*(char *)((int)pData + 8) == 0))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 0x1017);
        s32Val = *(int *)pData;
    }
    else
    {
        *(int *)((int)pData + 0x22b88) = *(int *)((int)pData + 0x22b88) + 1;
        s32Val = *(int *)pData;
    }
    CamOsMutexUnlock(&g_stCommonIspDev[s32Val].stIspMutexLock);
    return;
}

void LIBCAMERA_CameraIspCaptureRawWdmaDoneProc(void *pData, void *pParam)
{
    u32 u32Val;
    DRV_ISP_HANDLE handle;
    u32 nDevId;

    if ((pData != (void *)0) && (*(char *)((int)pData + 8) != 0))
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        nDevId = *(u32 *)pData;
        handle = DRV_ISP_GetHandle(nDevId);
        if (*(int *)((int)pData + 0x22b88) != 0)
        {
            COMMON_ISP_CmdqPreSwitchMode(*(MS_U32 *)pData, (MHAL_CMDQ_CmdqInterface_t *)0, E_ISP_CMDQ_IF_CB_RIU);
            DRV_ISP_DMA_RawStorePipeDisable(handle, 0);
            DRV_ISP_RegisterCallback(handle, E_ISP_CB_TYPE_ISP_WDMA0_DONE, (DrvIspCallback)0, (void *)0);
            ISPMID_DBG("[%s] Pipe0 DONE\n", __FUNCTION__);
        }
        ISPMID_DBG("[R]\n");
        *(int *)((int)pData + 0x22b88) = *(int *)((int)pData + 0x22b88) + 1;
        CamOsMutexUnlock(&g_stCommonIspDev[nDevId].stIspMutexLock);
        return;
    }
    u32Val = IspLogGetEn();
    if (u32Val & 2)
    {
        CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, 0x123f);
        return;
    }
    return;
}

int LIBCAMERA_CameraIspCapture3aStatistic(u32 nDevId, u32 nCh, u32 u32BufType, void *pVirAddr)
{
    u32 u32Val;
    void *pVal;
    CommonIspChData_t *pVal2;
    u32 num;
    u32 u32Val2;

    pVal2 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (pVal2 == (CommonIspChData_t *)0)
    {
        u32Val2 = nDevId;
        ISPMID_ERR("%s, nDevId = %d, data:NULL\n", __FUNCTION__, nDevId);
        return -1;
    }
    u32Val2 = u32BufType;
    switch (u32BufType)
    {
    case 0:
        pVal = (pVal2->_pstIspAllStatsRefBuf).pAE0;
        if ((pVal != (void *)0) && (pVirAddr != (void *)0))
        {
            CamOsMemcpy(pVirAddr, pVal, 0x1000);
        }
        num = 0x1000;
        goto next;
    case 1:
        pVal = (pVal2->_pstIspAllStatsRefBuf).pAWB;
        if ((pVal != (void *)0) && (pVirAddr != (void *)0))
        {
            CamOsMemcpy(pVirAddr, pVal, 0x8700);
        }
        num = 0x8700;
        goto next;
    case 2:
        pVal = (pVal2->_pstIspAllStatsRefBuf).pHisto0;
        if ((pVal != (void *)0) && (pVirAddr != (void *)0))
        {
            CamOsMemcpy(pVirAddr, pVal, 0x200);
        }
        num = 0x200;
        goto next;
    case 3:
        num = (pVal2->stIsp3dnrRefBufPoolInfo).nBufSize;
        pVal = (pVal2->stIsp3dnrRefBufPoolInfo).pVirt;
        break;
    case 4:
        num = (pVal2->stIsp3dnrHistBufPoolInfo).nBufSize;
        pVal = (pVal2->stIsp3dnrHistBufPoolInfo).pVirt;
        break;
    case 5:
        pVal = (pVal2->stIsp3dnrMotBufPoolInfo).pVirt;
        num = (pVal2->stIsp3dnrMotBufPoolInfo).nBufSize >> 1;
        break;
    case 6:
        num = (pVal2->stIspWdrBufPoolInfo).nBufSize;
        pVal = (pVal2->stIspWdrBufPoolInfo).pVirt;
        break;
    default:
        u32Val = IspLogGetEn();
        num = 0;
        if ((u32Val & 1) != 0)
        {
            num = 0;
            CamOsPrintf("LIBCAMERA_CameraIspCapture3aStatistic: Invalid type!!!!\n");
        }
        goto next;
    }
    if ((pVal != (void *)0) && (pVirAddr != (void *)0))
    {
        CamOsMemcpy(pVirAddr, pVal, num);
    }
next:
    ISPMID_DBG("[%d][%d]LIBCAMERA_CameraIspCapture3aStatistic: type=%d , BufAddr=%p, nCopySize = %d\n", nDevId, nCh, u32BufType, pVirAddr, num);
    return 0;
}

int LIBCAMERA_CameraIspGetAeStats(u32 nDevId, int nCh, int nAeWinSel, uint nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY)
{
    u16 u16Val;
    u32 u32Val;
    u32 num;
    void *src;
    CommonIspChData_t *pVal;
    int s32Val;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (pAvgs != (MS_AE_AVGS *)0)) &&
        ((pBlkX != (u32 *)0 && (pBlkY != (u32 *)0))))
    {
        u32Val = (u32)(pVal->_stIspCfgAttr).tAeWin.u2BlkNum_x;
        u16Val = (pVal->_stIspCfgAttr).tAeWin.u2BlkNum_y;
        *pBlkX = u32Val;
        *pBlkY = (u32)(pVal->_stIspCfgAttr).tAeWin.u2BlkNum_y;
        num = u32Val * u16Val * 4;
        if (nBufSize <= num)
        {
            num = nBufSize;
        }
        if (pVal->_bIspChnEn == 0)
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
            if (nAeWinSel == 0)
            {
                src = (pVal->_pstIspAllStatsRefBuf).pAE0;
            }
            else
            {
                if (nAeWinSel != 1)
                {
                    return 0;
                }
                src = (pVal->_pstIspAllStatsRefBuf).pAE1;
            }
            if (src == (void *)0)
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
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        num = -1;
    }
    return num;
}

int LIBCAMERA_CameraIspGetAwbStats(u32 nDevId, int nCh, int nAwbSrcSel, uint nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY)
{
    u16 u16Val;
    u32 u32Val;
    u32 u32Val2;
    void *src;
    CommonIspChData_t *pVal;
    int s32Val;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (pAvgs != (MS_AWB_AVGS *)0)) &&
        ((pBlkX != (u32 *)0 && (pBlkY != (u32 *)0))))
    {
        u32Val2 = (u32)(pVal->_stIspCfgAttr).tAwbWin.u2BlkNum_x;
        u16Val = (pVal->_stIspCfgAttr).tAwbWin.u2BlkNum_y;
        *pBlkX = u32Val2;
        *pBlkY = (u32)(pVal->_stIspCfgAttr).tAwbWin.u2BlkNum_y;
        u32Val = 0;
        if (pVal->_bIspChnEn != 0)
        {
            u32Val = u16Val * u32Val2 * 3;
            if (nBufSize <= u32Val)
            {
                u32Val = nBufSize;
            }
            if (nAwbSrcSel == 1)
            {
                src = (pVal->_pstIspAllStatsRefBuf).pAWB_short_frame;
            }
            else
            {
                src = (pVal->_pstIspAllStatsRefBuf).pAWB;
            }
            if (src != (void *)0)
            {
                CamOsMemcpy(pAvgs, src, u32Val);
            }
        }
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        u32Val = -1;
    }
    return u32Val;
}

int LIBCAMERA_CameraIspGetHistoStats(u32 nDevId, int nCh, int nHistoSel, uint nBufSize, u16 *pHisto)
{
    void *src;
    CommonIspChData_t *pVal;
    int s32Val;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh > 0x1f) || (pVal == (CommonIspChData_t *)0)) || (pHisto == (u16 *)0))
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        return -1;
    }
    if (pVal->_bIspChnEn == 0)
    {
        return 0;
    }
    if (nBufSize > 0xff)
    {
        nBufSize = 0x100;
    }
    if (nHistoSel == 1)
    {
        if ((pVal->_pstIspAllStatsRefBuf).pHisto1 != (void *)0)
        {
            src = (void *)((int)(pVal->_pstIspAllStatsRefBuf).pHisto0 + nBufSize);
        next:
            CamOsMemcpy(pHisto, src, nBufSize);
            return nBufSize;
        }
    }
    else if (nHistoSel == 2)
    {
        if ((pVal->_pstIspAllStatsRefBuf).pHisto0_Short_Frame != (void *)0)
        {
            CamOsMemset(pHisto, 0, nBufSize);
            return nBufSize;
        }
    }
    else if ((nHistoSel == 0) && (src = (pVal->_pstIspAllStatsRefBuf).pHisto0, src != (void *)0))
        goto next;
    return 0;
}

int LIBCAMERA_CameraIspGetAfStats(u32 nDevId, int nCh, uint nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num)
{
    void *pVal;
    CommonIspChData_t *pVal2;
    int s32Val;

    pVal2 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal2 != (CommonIspChData_t *)0)) &&
        (pAvgs != (MS_CAM_AF_STATS_ONE_ROW *)0))
    {
        if ((pVal2->_bIspChnEn == 0) || (row_num > 15))
        {
            nBufSize = 0;
        }
        else
        {
            pVal = (pVal2->_pstIspAllStatsRefBuf).pAF;
            if (pVal == (void *)0)
            {
                nBufSize = 0;
            }
            else
            {
                if (nBufSize > 0x1bf)
                {
                    nBufSize = 0x1c0;
                }
                CamOsMemcpy(pAvgs, (void *)(nBufSize * row_num + (int)pVal), nBufSize);
            }
        }
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal2);
        nBufSize = -1;
    }
    return nBufSize;
}

int LIBCAMERA_CameraIspGetRgbIrHistoStats(u32 nDevId, int nCh, uint nBufSize, u16 *pHisto)
{
    void *src;
    CommonIspChData_t *pVal;
    int s32Val;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (pHisto != (u16 *)0))
    {
        if ((pVal->_bIspChnEn == 0) || ((pVal->_stIspCfgAttr).eSnrRgbIrId == RGBIR_NONE))
        {
            nBufSize = 0;
        }
        else
        {
            src = (pVal->_pstIspAllStatsRefBuf).pRGBIR;
            if (src == (void *)0)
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
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        nBufSize = -1;
    }
    return nBufSize;
}

int LIBCAMERA_CameraIspGetVipHistoStats(u32 nDevId, int nCh, uint nBufSize, u16 *pHisto)
{
    void *src;
    CommonIspChData_t *pVal;
    int s32Val;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (pHisto != (u16 *)0))
    {
        if (pVal->_bIspChnEn == 0)
        {
            nBufSize = 0;
        }
        else
        {
            src = (pVal->_pstIspAllStatsRefBuf).pHistoVip;
            if (src == (void *)0)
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
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        nBufSize = -1;
    }
    return nBufSize;
}

int LIBCAMERA_CameraIspSetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    MS_CAM_AF_WINDOW_TYPE_t *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = pROI_data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pROI_data != (MS_CAM_AF_WINDOW_TYPE_t *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            (pVal->_stIspCfgAttr).tAfWin.u16AfRoiMode = (u16)pROI_data->mode;
            (pVal->_stIspCfgAttr).tAfWin.u16VerticalBlockNum = (u16)pROI_data->u32_vertical_block_number;
            pVal->_bIsRunStateExecIspPipe = 0x01;
            s32Val = 0;
        }
        else
        {
            s32Val = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfRoiMode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pROI_data != (MS_CAM_AF_WINDOW_TYPE_t *)0)) &&
        (pVal != (CommonIspChData_t *)0))
    {
        s32Val = 0;
        pROI_data->mode = (u32)(pVal->_stIspCfgAttr).tAfWin.u16AfRoiMode;
        pROI_data->u32_vertical_block_number = (u32)(pVal->_stIspCfgAttr).tAfWin.u16VerticalBlockNum;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfBNR(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    u32 u32Val;
    int s32Val;
    char *szFmt;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if (!(stMSU32 & 0x20))
        {
            if ((pVal->_stIspCfgAttr).u8AfSource != 0)
            {
                u32Val = IspLogGetEn();
                if (u32Val & 2)
                {
                    pVal = (CommonIspChData_t *)(u32)(pVal->_stIspCfgAttr).u8AfSource;
                    szFmt = "[%s] Fail, nDevId = %u, nCh = %u, AFSource:%u not support\n";
                    goto next;
                }
                goto next2;
            }
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfBNR, data, 2);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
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
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(data, &(pVal->_stIspCfgAttr).tAfBNR, 2);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    MS_CAM_AF_YPARAM *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = pdata;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pdata != (MS_CAM_AF_YPARAM *)0)) && (pVal != (CommonIspChData_t *)0)) && (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfYParam, pdata, 3);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfYParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pdata != (MS_CAM_AF_YPARAM *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(pdata, &(pVal->_stIspCfgAttr).tAfYParam, 3);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    CommonIspChData_t *pVal;
    MS_CAM_AF_SOURCE_e *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = pdata;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pdata != (MS_CAM_AF_SOURCE_e *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        s32Val = 0;
        (pVal->_stIspCfgAttr).u8AfSource = (u8)*pdata;
        pVal->_bIsRunStateExecIspPipe = 0x01;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfSource(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pdata != (MS_CAM_AF_SOURCE_e *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        s32Val = 0;
        *pdata = (u32)(pVal->_stIspCfgAttr).u8AfSource;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    CommonIspChData_t *pVal;
    MS_CAM_AE_SOURCE_e *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = pdata;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pdata != (MS_CAM_AE_SOURCE_e *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        *(u8 *)&(pVal->_stIspCfgAttr).aeSource = (u8)(*pdata);
        CamOsMemset(&(pVal->_stIspCfgAttr).tAeWinCropMax, 0, 0x10);
        s32Val = 0;
        pVal->_bIsRunStateExecIspPipe = 0x01;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAeSource(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pdata != (MS_CAM_AE_SOURCE_e *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        s32Val = 0;
        *pdata = (u32) * (u8 *)&(pVal->_stIspCfgAttr).aeSource;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    ISP_AWB_SOURCE_SELECT_e stISPAWBSOURCESELECTe;
    CommonIspChData_t *pVal;
    MS_CAM_AWB_SOURCE_Exposure_t *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = pdata;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pdata != (MS_CAM_AWB_SOURCE_Exposure_t *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stISPAWBSOURCESELECTe = pdata->eAwbSrcSE;
        s32Val = 0;
        *(u8 *)&(pVal->_stIspCfgAttr).awbSource = (u8)(stISPAWBSOURCESELECTe);
        pVal->_eIspAwbSrcSel = stISPAWBSOURCESELECTe & 0xff;
        pVal->_bIsRunStateExecIspPipe = 0x01;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}










int LIBCAMERA_CameraIspGetAwbSource(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_Exposure_t *pdata)
{
    int s32Val;
    ISP_AWB_SOURCE_SELECT_e stISPAWBSOURCESELECTe;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pdata != (MS_CAM_AWB_SOURCE_Exposure_t *)0)) &&
        (pVal != (CommonIspChData_t *)0))
    {
        s32Val = 0;
        stISPAWBSOURCESELECTe = pVal->_eIspAwbSrcSel;
        pdata->eAwbSrcSE = stISPAWBSOURCESELECTe;
        pdata->eAwbSrcLE = stISPAWBSOURCESELECTe;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    MS_CAM_AF_WIN *src;
    IspAfSubWin_t *dest;
    IspAfSubWin_t *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pdata != (MS_CAM_AF_WINDOW_TYPE_t *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if (!(stMSU32 & 0x20))
        {
            src = pdata->stParaAPI;
            dest = (pVal->_stIspCfgAttr).tAfWin.AfSubWin;
            do
            {
                pVal2 = dest + 1;
                CamOsMemcpy(dest, src, 0x10);
                src++;
                pVal->_bIsRunStateExecIspPipe = 0x01;
                dest = pVal2;
            } while ((IspAfFilterAttr_t *)pVal2 != &(pVal->_stIspCfgAttr).tAfFilterAttr);
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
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
    CommonIspChData_t *pVal2;

    pVal2 = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((((nCh < 0x20) && (pdata != (MS_CAM_AF_WINDOW_TYPE_t *)0)) &&
         (pVal2 != (CommonIspChData_t *)0)) &&
        (((pVal2->_stIspSnrInfo).nWidth != 0 && ((pVal2->_stIspSnrInfo).nHeight != 0))))
    {
        src = (pVal2->_stIspCfgAttr).tAfWin.AfSubWin;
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
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal2);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfWinPixelCount(u32 nDevId, int nCh, MS_CAM_AF_WIN_PX_CNT_TYPE_t *pdata)
{
    u8 u8Val;
    u16 u16Val;
    u32 u32Val;
    int s32Val;
    u32 u32Val2;
    int s32Val2;
    u32 u32Val3;
    u32 u32Val4;
    u32 u32Val5;
    int s32Val3;
    int s32Val4;
    u32 u32Val6;
    u32 u32Val7;
    CommonIspChData_t *pVal;
    u32 u32Val8;
    u32 u32Val9;
    IspAfSubWin_t *pVal2;
    u32 u32Val10;
    MI_U32 *pVal3;
    u32 *pu32Val;
    u32 u32Val11;
    u32 u32Val12;
    MS_CAM_AF_WIN_PX_CNT_ONE_ROW *pVal4;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((((nCh < 0x20) && (pdata != (MS_CAM_AF_WIN_PX_CNT_TYPE_t *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (((pVal->_stIspSnrInfo).nWidth != 0 && ((pVal->_stIspSnrInfo).nHeight != 0))))
    {
        if ((pVal->_stIspCfgAttr).tAfPeakMode.iir1_en == 0)
        {
            u32Val = 1;
        }
        else
        {
            u32Val = (u32)(u8)((pVal->_stIspCfgAttr).tAfPeakMode.subsample + 1);
        }
        if ((pVal->_stIspCfgAttr).tAfPeakMode.iir2_en == 0)
        {
            u32Val10 = 1;
        }
        else
        {
            u32Val10 = (u32)(u8)((pVal->_stIspCfgAttr).tAfPeakMode.subsample + 1);
        }
        u16Val = (pVal->_stIspCfgAttr).tAfWin.u16AfRoiMode;
        if (u16Val == 0)
        {
            pVal2 = (pVal->_stIspCfgAttr).tAfWin.AfSubWin;
            pVal3 = pdata[-1].win_px_cnt[15].u32Src2Cnt + 15;
            do
            {
                u32Val4 = (pVal->_stIspCfgAttr).tAfWin.u32InHeight;
                u32Val6 = (pVal->_stIspCfgAttr).tAfWin.u32InWidth;
                u32Val11 = pVal2->x_start * u32Val6;
                u32Val2 = u32Val6 * pVal2->x_end;
                u32Val3 = u32Val4 * pVal2->y_start >> 10;
                u32Val8 = u32Val11 >> 10;
                u32Val7 = u32Val2 >> 10;
                u32Val5 = pVal2->y_end * u32Val4 >> 10;
                if ((pVal->_stIspCfgAttr).u8AfSource == 0)
                {
                next:
                    u32Val3 = (u32Val3 + 3 >> 2) << 1;
                    s32Val = (u32Val7 + 3 >> 2) * 2 + -3;
                    u32Val8 = (u32Val8 + 3 >> 2) << 1;
                    u32Val5 = (u32Val5 + 3 >> 2) << 1;
                    if (s32Val == 0)
                    {
                        s32Val = 1;
                    }
                }
                else
                {
                    u8Val = (pVal->_stIspCfgAttr).tAfGMode.gmode_en;
                    if (u8Val != 0x01)
                    {
                        if (u8Val != 0)
                            goto next;
                        u32Val8 = (u32Val11 >> 12) << 1;
                        u32Val7 = (u32Val2 >> 12) << 1;
                    }
                    s32Val = u32Val7 - 1;
                    if (s32Val == 0)
                    {
                        s32Val = 1;
                    }
                }
                s32Val3 = u32Val5 - 2;
                pVal2++;
                if (s32Val3 == 0)
                {
                    s32Val3 = 1;
                }
                s32Val4 = (s32Val3 + 1) - u32Val3;
                s32Val3 = ((s32Val) / (u32Val));
                s32Val2 = (((u32Val - 1) + u32Val8) / (u32Val));
                pVal3[1] = s32Val4 * ((s32Val3 + 1) - s32Val2);
                s32Val = ((s32Val) / (u32Val10));
                s32Val3 = (((u32Val10 - 1) + u32Val8) / (u32Val10));
                pVal3[0x11] = s32Val4 * ((s32Val + 1) - s32Val3);
                pVal3++;
            } while (&(pVal->_stIspCfgAttr).tAfFilterAttr != (IspAfFilterAttr_t *)pVal2);
        }
        else if (u16Val == 1)
        {
            for (u32Val12 = 0; u32Val2 = u32Val12 & 0xff,
                u32Val2 < (pVal->_stIspCfgAttr).tAfWin.u16VerticalBlockNum;
                 u32Val12++)
            {
                pu32Val = &(pVal->_stIspCfgAttr).tAfWin.AfSubWin[0].x_end;
                pVal4 = pdata->win_px_cnt + u32Val2;
                do
                {
                    u32Val6 = (pVal->_stIspCfgAttr).tAfWin.u32InWidth;
                    u32Val4 = (pVal->_stIspCfgAttr).tAfWin.u32InHeight;
                    u32Val3 = u32Val6 * ((IspAfSubWin_t *)(pu32Val + -2))->x_start;
                    u32Val5 = u32Val6 * *pu32Val;
                    u32Val9 = u32Val3 >> 10;
                    u32Val7 = u32Val4 * (pVal->_stIspCfgAttr).tAfWin.AfSubWin[u32Val2].y_start >> 10;
                    u32Val11 = u32Val5 >> 10;
                    u32Val8 = (pVal->_stIspCfgAttr).tAfWin.AfSubWin[u32Val2].y_end * u32Val4 >> 10;
                    if ((pVal->_stIspCfgAttr).u8AfSource == 0)
                    {
                    next2:
                        u32Val7 = (u32Val7 + 3 >> 2) << 1;
                        s32Val = (u32Val11 + 3 >> 2) * 2 + -3;
                        u32Val9 = (u32Val9 + 3 >> 2) << 1;
                        u32Val8 = (u32Val8 + 3 >> 2) << 1;
                        if (s32Val == 0)
                        {
                            s32Val = 1;
                        }
                    }
                    else
                    {
                        u8Val = (pVal->_stIspCfgAttr).tAfGMode.gmode_en;
                        if (u8Val != 0x01)
                        {
                            if (u8Val != 0)
                                goto next2;
                            u32Val9 = (u32Val3 >> 12) << 1;
                            u32Val11 = (u32Val5 >> 12) << 1;
                        }
                        s32Val = u32Val11 - 1;
                        if (s32Val == 0)
                        {
                            s32Val = 1;
                        }
                    }
                    s32Val3 = u32Val8 - 2;
                    pu32Val += 4;
                    if (s32Val3 == 0)
                    {
                        s32Val3 = 1;
                    }
                    s32Val4 = (s32Val3 + 1) - u32Val7;
                    s32Val3 = ((s32Val) / (u32Val));
                    s32Val2 = (((u32Val - 1) + u32Val9) / (u32Val));
                    pVal4->u32Src1Cnt[0] = s32Val4 * ((s32Val3 + 1) - s32Val2);
                    s32Val = ((s32Val) / (u32Val10));
                    s32Val3 = (((u32Val10 - 1) + u32Val9) / (u32Val10));
                    pVal4->u32Src2Cnt[0] = ((s32Val + 1) - s32Val3) * s32Val4;
                    pVal4 = (MS_CAM_AF_WIN_PX_CNT_ONE_ROW *)(pVal4->u32Src1Cnt + 1);
                } while ((u32 *)&(pVal->_stIspCfgAttr).tAfFilterAttr.iir1_b2 != pu32Val);
            }
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    MS_CAM_AF_FILTER_ATTR *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = pAFFilterAttr;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pAFFilterAttr != (MS_CAM_AF_FILTER_ATTR *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfFilterAttr, pAFFilterAttr, 0x54);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pAFFilterAttr != (MS_CAM_AF_FILTER_ATTR *)0)) &&
        (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(pAFFilterAttr, &(pVal->_stIspCfgAttr).tAfFilterAttr, 0x54);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfFilterSq(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfFilterSq, data, 0x5a);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfFilterSq(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(data, &(pVal->_stIspCfgAttr).tAfFilterSq, 0x5a);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfPreFilter(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfPreFilter, data, 12);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfPreFilter(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(data, &(pVal->_stIspCfgAttr).tAfPreFilter, 12);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfFirFilter(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfFirFilter, data, 3);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfFirFilter(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(data, &(pVal->_stIspCfgAttr).tAfFirFilter, 3);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfYMap(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfYMap, data, 0x1e);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfYMap(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(data, &(pVal->_stIspCfgAttr).tAfYMap, 0x1e);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfLdg(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfLdg, data, 0x28);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfLdg(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(data, &(pVal->_stIspCfgAttr).tAfLdg, 0x28);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfPeakMode(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfPeakMode, data, 4);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAfPeakMode(u32 nDevId, int nCh, void *data)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0))
    {
        CamOsMemcpy(data, &(pVal->_stIspCfgAttr).tAfPeakMode, 4);
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfGMode(u32 nDevId, int nCh, const void *data)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    u32 u32Val;
    int s32Val;
    char *szFmt;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    void *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = data;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (data != (void *)0)) && (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x20) == 0)
        {
            if ((pVal->_stIspCfgAttr).u8AfSource == 0)
            {
                u32Val = IspLogGetEn();
                if (u32Val & 2)
                {
                    pVal = (CommonIspChData_t *)(u32)(pVal->_stIspCfgAttr).u8AfSource;
                    szFmt = "[%s] Fail, nDevId = %u, nCh = %u, AFSource:%u not support\n";
                    goto next;
                }
                goto next2;
            }
            CamOsMemcpy(&(pVal->_stIspCfgAttr).tAfGMode, data, 1);
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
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
    MS_BOOL bVal;
    u8 u8Val;
    u32 u32Val;
    u32 u32Val2;

    bVal = COMMON_ISP_SensorBindExist(pChData->_uIspSensorBindId);
    u32Val2 = 0;
    if (bVal != 0)
    {
        u32Val2 = (pChData->_stIspSnrInfo).nAEGainDelay;
        u32Val = (pChData->_stIspSnrInfo).nAEShutterDelay;
        if (u32Val2 < u32Val)
        {
            u32Val2 = u32Val;
        }
    }
    u8Val = LIBCAMERA_IspMidIsFrameMode(pChData->_eIspRunMode);
    if (u8Val != 0)
    {
        u32Val2 += 2;
    }
    bVal = HalIspIsPreRotMode(pChData->_eIspRotationType);
    if (bVal != 0)
    {
        u32Val2++;
    }
    return u32Val2 + 1;
}


int LIBCAMERA_CameraIspGetAwbCurStatus(u32 nDevId, int nCh, CusAWBInfo_t *pStatus)
{
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (pStatus != (CusAWBInfo_t *)0))
    {
        s32Val = 0;
        if ((pVal->_uIspCtrlFlag & 0x20) != 0)
        {
            s32Val = 0;
            pStatus->AvgBlkX = (u32)(pVal->_stIspCfgAttr).tAwbWin.u2BlkNum_x;
            pStatus->AvgBlkY = (u32)(pVal->_stIspCfgAttr).tAwbWin.u2BlkNum_y;
            pStatus->CurRGain = (u32)(pVal->tAwb).tAwbOutput.tGain.nRgain;
            pStatus->CurGGain = (u32)(pVal->tAwb).tAwbOutput.tGain.nGrgain;
            pStatus->CurBGain = (u32)(pVal->tAwb).tAwbOutput.tGain.nBgain;
            pStatus->i4BVx16384 = (pVal->tAe).tAeOutput.i4BVx16384;
            stMSU32 = (pVal->tAe).tAeOutput.CurYx10;
            pStatus->HDRMode = 0;
            *(u8 *)&pStatus->nChSync3AType = 0;
            pStatus->WeightY = stMSU32;
            *(u8 *)((int)&pStatus->nChSync3AType + 1) = 0;
            *(u8 *)((int)&pStatus->nChSync3AType + 2) = 0;
            *(u8 *)((int)&pStatus->nChSync3AType + 3) = 0;
            pStatus->nGroupSyncChNum = 0;
            *(u8 *)&pStatus->nAwbStatsPostProcessing = 0;
            *(u8 *)((int)&pStatus->nAwbStatsPostProcessing + 1) = 0;
            *(u8 *)((int)&pStatus->nAwbStatsPostProcessing + 2) = 0;
            *(u8 *)((int)&pStatus->nAwbStatsPostProcessing + 3) = 0;
        }
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAwbParam(u32 nDevId, int nCh, CusAwbOutput_t *pParam)
{
    int s32Val;
    CommonIspChData_t *pIspChData;

    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pIspChData != (CommonIspChData_t *)0)) &&
        (pParam != (CusAwbOutput_t *)0))
    {
        if ((pIspChData->_uIspCtrlFlag & 0x20) &&
            (pIspChData->_uIspCus3aFlag & 0x20))
        {
            if (pParam->Change != 0)
            {
                (pIspChData->tAwb).tAwbOutput.tGain.nRgain = (MS_U16)pParam->R_gain;
                (pIspChData->tAwb).tAwbOutput.tGain.nGrgain = (MS_U16)pParam->G_gain;
                (pIspChData->tAwb).tAwbOutput.tGain.nGbgain = (MS_U16)pParam->G_gain;
                (pIspChData->tAwb).tAwbOutput.tGain.nBgain = (MS_U16)pParam->B_gain;
                (pIspChData->tAwb).tAwbOutput.nColorTmp = (MS_U16)pParam->ColorTmp;
            }
            if (!(g_nIspDbgSkipFuncFlag & 2))
            {
                COMMON_ISP_ProcFrameIQ(pIspChData, E_ISP_STATE_SET_AWB);
            }
        }
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChData);
        s32Val = -1;
    }
    return s32Val;
}



int LIBCAMERA_CameraIspSetAeWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    u32 u32Val;
    int s32Val;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    u32Val = nDevId;
    s32Val = nCh;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        if ((nBlkNumX == 0x80) && (nBlkNumY == 0x5a))
        {
            stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
            if ((stMSU32 & 8) == 0)
            {
                (pVal->_stIspCfgAttr).tAeWin.u2BlkNum_x = 0x80;
                (pVal->_stIspCfgAttr).tAeWin.u2BlkNum_y = 0x5a;
                pVal->_bIsRunStateExecIspPipe = 0x01;
            }
            return 0;
        }
        ISPMID_ERR("[%s] error!AE block number must be 32x32. New is (%d, %d)\n", __FUNCTION__, nBlkNumX, nBlkNumY);
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
    }
    return -1;
}

int LIBCAMERA_CameraIspSetAeWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    u32 u32Val;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    u32 u32Val2;
    u8 u8Vals[20];

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if (((pVal == (CommonIspChData_t *)0) || (pVal->_bIspChnEn == 0)) ||
        (stDRVISPHANDLE == (DRV_ISP_HANDLE)0))
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    else
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 8) == 0)
        {
            CamOsMemcpy(u8Vals, &(pVal->_stIspCfgAttr).tAeWinCrop, 0x10);
            (pVal->_stIspCfgAttr).tAeWin.u2BlkSize_x = 0;
            (pVal->_stIspCfgAttr).tAeWin.u2BlkSize_y = 0;
            u32Val2 = (u32)(pVal->_stIspCfgAttr).u16InWidth;
            u32Val = (u32)(pVal->_stIspCfgAttr).u16InHeight;
            (pVal->_stIspCfgAttr).tAeWinCrop.x = u32Val2 * pstRect->x >> 10;
            (pVal->_stIspCfgAttr).tAeWinCrop.y = u32Val * pstRect->y >> 10;
            (pVal->_stIspCfgAttr).tAeWinCrop.w = u32Val2 * pstRect->w >> 10;
            (pVal->_stIspCfgAttr).tAeWinCrop.h = u32Val * pstRect->h >> 10;
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAwbWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x10) == 0)
        {
            if (nBlkNumX == 0)
            {
                nBlkNumX = 4;
            }
            (pVal->_stIspCfgAttr).tAwbWin.AccEnhanceRatio = acc_enh_ratio;
            if (nBlkNumY == 0)
            {
                nBlkNumY = 2;
            }
            (pVal->_stIspCfgAttr).tAwbWin.u2BlkVaild_x = (MS_U16)nBlkNumX;
            (pVal->_stIspCfgAttr).tAwbWin.u2BlkVaild_y = (MS_U16)nBlkNumY;
            pVal->_bIsRunStateExecIspPipe = 0x01;
            s32Val = 0;
        }
        else
        {
            s32Val = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAwbWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    u32 u32Val;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    u32 u32Val2;
    u8 u8Vals[20];

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if (((pVal == (CommonIspChData_t *)0) || (pVal->_bIspChnEn == 0)) ||
        (stDRVISPHANDLE == (DRV_ISP_HANDLE)0))
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    else
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 0x10) == 0)
        {
            CamOsMemcpy(u8Vals, &(pVal->_stIspCfgAttr).tAwbWinCrop, 0x10);
            u32Val2 = (u32)(pVal->_stIspCfgAttr).u16InWidth;
            u32Val = (u32)(pVal->_stIspCfgAttr).u16InHeight;
            (pVal->_stIspCfgAttr).tAwbWinCrop.x = u32Val2 * pstRect->x >> 10;
            (pVal->_stIspCfgAttr).tAwbWinCrop.y = u32Val * pstRect->y >> 10;
            (pVal->_stIspCfgAttr).tAwbWinCrop.w = u32Val2 * pstRect->w >> 10;
            (pVal->_stIspCfgAttr).tAwbWinCrop.h = u32Val * pstRect->h >> 10;
            pVal->_bIsRunStateExecIspPipe = 0x01;
        }
        s32Val = 0;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetAwbWinBlock(u32 nDevId, int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    CommonIspChData_t *pVal;
    u32 *pu32Val;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pu32Val = pnBlkNumX;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)) && (((pnBlkNumX != (u32 *)0 && (pnBlkNumY != (u32 *)0)) && (pacc_enh_ratio != (u8 *)0))))
    {
        s32Val = 0;
        *pnBlkNumX = (u32)(pVal->_stIspCfgAttr).tAwbWin.u2BlkVaild_x;
        *pnBlkNumY = (u32)(pVal->_stIspCfgAttr).tAwbWin.u2BlkVaild_y;
        *pacc_enh_ratio = (pVal->_stIspCfgAttr).tAwbWin.AccEnhanceRatio;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetHistoWins(u32 nDevId, int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pVal;
    MS_CAM_AE_HIST_WIN *pVal2;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    pVal2 = pHistoWin;
    stDRVISPHANDLE = DRV_ISP_GetHandle(nDevId);
    if ((((nCh < 0x20) && (pHistoWin != (MS_CAM_AE_HIST_WIN *)0)) &&
         (pVal != (CommonIspChData_t *)0)) &&
        (stDRVISPHANDLE != (DRV_ISP_HANDLE)0))
    {
        stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nCh);
        if ((stMSU32 & 8) == 0)
        {
            pVal->_bIsRunStateExecIspPipe = 0x01;
            s32Val = 0;
        }
        else
        {
            s32Val = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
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

    if (nCh >= 32 || pHistoWin == NULL || pIspChData == NULL || handle == NULL)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChData);
        return -1;
    }
    ret = DRV_ISP_GetHistoWins(handle, &tWin, pHistoWin->u2WinIdx);
    if (ret == 0)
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
    CommonIspChData_t *pVal;
    int s32Val;
    CameraAeStatsPostProcessing_e stCameraAeStatsPostPro;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((nCh < 0x20) && (pVal != (CommonIspChData_t *)0))
    {
        if (eAeStatsPostProcessing < E_CAMERA_AE_STATS_PP_TYPE_MAX)
        {
            return 0;
        }
        stCameraAeStatsPostPro = eAeStatsPostProcessing;
        ISPMID_ERR("[%s] Error, eAeStatsPostProcessing = %d out of range\n", __FUNCTION__, eAeStatsPostProcessing);
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
    }
    return -1;
}

int CameraSetAwbStatsPostProcessing(u32 nDevId, int nCh, CameraAwbStatsPostProcessing_e eAwbStatsPostProcessing)
{
    CommonIspChData_t *pVal;
    int s32Val;
    CameraAwbStatsPostProcessing_e stCameraAwbStatsPostPr;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((nCh < 0x20) && (pVal != (CommonIspChData_t *)0))
    {
        if (eAwbStatsPostProcessing < E_CAMERA_AWB_STATS_PP_TYPE_MAX)
        {
            return 0;
        }
        stCameraAwbStatsPostPr = eAwbStatsPostProcessing;
        ISPMID_ERR("[%s] Error, eAwbStatsPostProcessing = %d out of range\n", __FUNCTION__, eAwbStatsPostProcessing);
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
    }
    return -1;
}

int LIBCAMERA_CameraIspGetAfCurStatus(u32 nDevId, int nCh, CusAFInfo_t *pStatus)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (pStatus != (CusAFInfo_t *)0))
    {
        s32Val = 0;
        *(u8 *)&pStatus->CurPos = 0;
        *(u8 *)((int)&pStatus->CurPos + 1) = 0;
        *(u8 *)((int)&pStatus->CurPos + 2) = 0;
        *(u8 *)((int)&pStatus->CurPos + 3) = 0;
        *(u8 *)&pStatus->MinPos = 0;
        *(u8 *)((int)&pStatus->MinPos + 1) = 0;
        *(u8 *)((int)&pStatus->MinPos + 2) = 0;
        *(u8 *)((int)&pStatus->MinPos + 3) = 0;
        *(u8 *)&pStatus->MaxPos = 0;
        *(u8 *)((int)&pStatus->MaxPos + 1) = 0;
        *(u8 *)((int)&pStatus->MaxPos + 2) = 0;
        *(u8 *)((int)&pStatus->MaxPos + 3) = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAfParam(u32 nDevId, int nCh, CusAfResult_t *pInput)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) && (pInput != (CusAfResult_t *)0))
    {
        s32Val = 0;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspGetInputSize(u32 nDevId, int nCh, MS_CAM_AE_AWB_CROP_SIZE *pSize)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) &&
        (pSize != (MS_CAM_AE_AWB_CROP_SIZE *)0))
    {
        s32Val = 0;
        pSize->u2CropW = (pVal->_stIspCfgAttr).u16IQWidth;
        pSize->u2CropH = (pVal->_stIspCfgAttr).u16IQHeight;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAeOpMode(u32 nDevId, int nCh, CusAeOpMode_e eAeOpMode)
{
    u32 u32Val;
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((nCh < 0x20) && (pVal != (CommonIspChData_t *)0))
    {
        pVal->eAeOpMode = eAeOpMode;
        u32Val = IspLogGetEn();
        s32Val = 0;
        if ((u32Val & 1) != 0)
        {
            CamOsPrintf("%s Mode:%d\n", __FUNCTION__, pVal->eAeOpMode);
            s32Val = 0;
        }
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSensorI2cRead(u32 nDevId, uint nCh, CusSensorI2cParam_t *ptI2cParam)
{
    MS_BOOL bVal;
    int s32Val;
    CommonIspChData_t *pVal;
    SensorI2cParam_t stSensorI2cParam;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) &&
        (bVal = COMMON_ISP_SensorBindExist(pVal->_uIspSensorBindId), bVal != 0))
    {
        CamOsMemcpy(&stSensorI2cParam, ptI2cParam, 0x18);
        (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_I2cRead)(pVal->_uIspSensorBindId, &stSensorI2cParam);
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
    MS_BOOL bVal;
    int s32Val;
    CommonIspChData_t *pVal;
    SensorI2cParam_t stSensorI2cParam;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pVal != (CommonIspChData_t *)0)) &&
        (bVal = COMMON_ISP_SensorBindExist(pVal->_uIspSensorBindId), bVal != 0))
    {
        CamOsMemcpy(&stSensorI2cParam, ptI2cParam, 0x18);
        (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_I2cWrite)(pVal->_uIspSensorBindId, &stSensorI2cParam);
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
        (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_SetFPS)(nSnrId, nFps);
        (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify)(nVifCh, E_SENSOR_FRAME_ACTIVE);
        return;
    }
    return;
}

void CameraDebugSetControlFlag(u32 nDevId, int nCh, u32 nItem, unsigned char bEn)
{
    u32 u32Val;
    u32 u32Val2;
    CommonIspChData_t *pVal;
    int s32Val;

    u32Val = 1 << (nItem & 0xff);
    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    s32Val = nCh;
    if (pVal == (CommonIspChData_t *)0)
    {
        if (bEn == 0)
        {
            u32Val = g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] & ~u32Val;
        }
        else
        {
            u32Val = g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] | u32Val;
        }
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = u32Val | 0x80000000;
        u32Val = IspLogGetEn();
        if (!(u32Val & 1))
        {
            return;
        }
        u32Val2 = g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh];
        pVal = (CommonIspChData_t *)0;
    }
    else
    {
        if (bEn == 0)
        {
            u32Val2 = pVal->_uIspCtrlFlag & ~u32Val;
        }
        else
        {
            u32Val2 = pVal->_uIspCtrlFlag | u32Val;
        }
        pVal->_uIspCtrlFlag = u32Val2;
        u32Val = IspLogGetEn();
        if (!(u32Val & 1))
        {
            return;
        }
        u32Val2 = pVal->_uIspCtrlFlag;
    }
    CamOsPrintf("[%d][%d] pIspChData:[%p], nCtrlFlag = 0x%x\n", nDevId, nCh, pVal, u32Val2);
    return;
}



void CameraDebugAE(u32 nDevId, int nCh, int cmd, int val)
{
    u32 u32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((pVal == (CommonIspChData_t *)0) || (pVal->_bIspChnEn == 0))
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pVal);
            return;
        }
    }
    else if ((u32)(cmd * 4) < 8)
    {
        *(int *)((int)(&(pVal->tAe).tAeOutput + 1) + 0x4c + cmd * 4 + -0x4c) = val;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            CamOsPrintf("[DbgAE] cmd out of range!!\n");
            return;
        }
    }
    return;
}

void CameraDebugAWB(u32 nDevId, int nCh, int cmd, int val)
{
    u32 u32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((pVal == (CommonIspChData_t *)0) || (pVal->_bIspChnEn == 0))
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pVal);
            return;
        }
    }
    else if ((u32)(cmd * 4) < 0x14)
    {
        *(int *)((int)(&(pVal->tAwb).tAwbOutput + 1) + 0x30 + cmd * 4 + -0x30) = val;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            CamOsPrintf("[DbgAWB] cmd out of range!!\n");
            return;
        }
    }
    return;
}

void CameraDebugAF(int nCh, int cmd, int val)
{
}

void CameraDebugIQ(u32 nDevId, int nCh, int cmd, int val)
{
    u32 u32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if ((pVal == (CommonIspChData_t *)0) || (pVal->_bIspChnEn == 0))
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pVal);
            return;
        }
    }
    else if ((u32)(cmd * 4) < 0x98)
    {
        (&((IQDEBUG_t *)(&pVal->tIq[pVal->_uIspIqActIndex].tIqOutput + 1))->IQ_DEBUG_ENABLE_IQ)[cmd] = val;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            CamOsPrintf("[DbgIQ] cmd out of range!!\n");
            return;
        }
    }
    return;
}

unsigned int CameraIsp_GetVifHdrChOffset(void)
{
    return DRV_ISP_VifGetHdrChOffset();
}

void LIBCAMERA_CmdqRegWM(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal, ushort nMask)
{
    u32 u32Val;
    MS_S32 stMSS32;

    if (nDevId == 0)
    {
        stMSS32 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_WriteRegCmdqMask)(g_stCommonIspDev[0]._pstIspCurCmdqHnd, uRiuAddr, uVal, nMask);
        if (stMSS32 != 0)
        {
            u32Val = IspLogGetEn();
            if (u32Val & 2)
            {
                CamOsPrintf("CmdQ LIBCAMERA_CmdqRegWM error %d\n", stMSS32);
                return;
            }
        }
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, 1);
            return;
        }
    }
    return;
}

void LIBCAMERA_CmdqRegW(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal)
{
    u32 u32Val;
    MS_S32 stMSS32;

    if (nDevId == 0)
    {
        stMSS32 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_WriteRegCmdq)(g_stCommonIspDev[0]._pstIspCurCmdqHnd, uRiuAddr, uVal);
        if (stMSS32 != 0)
        {
            u32Val = IspLogGetEn();
            if (u32Val & 2)
            {
                CamOsPrintf("CmdQ LIBCAMERA_CmdqRegW error %d\n", stMSS32);
                return;
            }
        }
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, 1);
            return;
        }
    }
    return;
}

uint LIBCAMERA_CmdqRegWMaskMulti(uint nDevId, IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, ushort u16Size)
{
    MS_U32 stMSU32;

    if (nDevId == 0)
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
    u32 u32Val;
    MS_S32 stMSS32;

    if (nDevId == 0)
    {
        stMSS32 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_CmdqPollRegBits)(g_stCommonIspDev[0]._pstIspCurCmdqHnd, uRiuAddr, uVal, uMask, 0x01);
        if (stMSS32 != 0)
        {
            ISPMID_ERR("CmdQ LIBCAMERA_CmdqRegW error %d\n", stMSS32);
        }
    }
    else
    {
        u32Val = nDevId;
        ISPMID_ERR("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, 1);
        stMSS32 = -1;
    }
    return stMSS32;
}

void LIBCAMERA_CmdqDelay(uint nDevId, IspCmdqIf_t *pThis, uint uTimeNs)
{
    u32 u32Val;
    MS_S32 stMSS32;

    if (nDevId == 0)
    {
        stMSS32 = (*(g_stCommonIspDev[0]._pstIspCurCmdqHnd)->MHAL_CMDQ_CmdDelay)(g_stCommonIspDev[0]._pstIspCurCmdqHnd, uTimeNs);
        if (stMSS32 != 0)
        {
            u32Val = IspLogGetEn();
            if (u32Val & 2)
            {
                CamOsPrintf("LIBCAMERA_CmdqDelay error %d\n", stMSS32);
                return;
            }
        }
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, 1);
            return;
        }
    }
    return;
}

void LIBCAMERA_CmdqBufModeRegWM(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal, ushort nMask)
{
    u32 u32Val;
    void *pVal;
    u32 u32Val2;

    if (nDevId == 0)
    {
        if (g_stCommonIspDev[0].hIspCmdqBufPoolHnd != (BufPoolHandle)0)
        {
            if (g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                    [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] <
                g_stCommonIspDev[0].u32IspCmdqBufPoolUnitSize >> 3)
            {
                pVal = BufGetVirtAddr(g_stCommonIspDev[0].hIspCmdqBufWorkingHnd
                                          [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex]);
                u32Val2 = g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                              [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex];
                *(u32 *)((int)pVal + u32Val2 * 8) = uRiuAddr;
                *(u16 *)((int)pVal + u32Val2 * 8 + 4) = uVal;
                *(u16 *)((int)pVal + u32Val2 * 8 + 6) = nMask;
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
                u32Val = IspLogGetEn();
                if (u32Val & 2)
                {
                    CamOsPrintf("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
                    return;
                }
            }
        }
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__,
                        nDevId, 1);
            return;
        }
    }
    return;
}

void LIBCAMERA_CmdqBufModeRegW(uint nDevId, IspCmdqIf_t *pThis, uint uRiuAddr, ushort uVal)
{
    u32 u32Val;
    void *pVal;
    u32 u32Val2;

    if (nDevId == 0)
    {
        if (g_stCommonIspDev[0].hIspCmdqBufPoolHnd != (BufPoolHandle)0)
        {
            if (g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                    [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] <
                g_stCommonIspDev[0].u32IspCmdqBufPoolUnitSize >> 3)
            {
                pVal = BufGetVirtAddr(g_stCommonIspDev[0].hIspCmdqBufWorkingHnd
                                          [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex]);
                u32Val2 = g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                              [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex];
                *(u32 *)((int)pVal + u32Val2 * 8) = uRiuAddr;
                *(u16 *)((int)pVal + u32Val2 * 8 + 4) = uVal;
                *(u16 *)((int)pVal + u32Val2 * 8 + 6) = 0xffff;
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
                u32Val = IspLogGetEn();
                if (u32Val & 2)
                {
                    CamOsPrintf("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
                    return;
                }
            }
        }
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("[%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__,
                        nDevId, 1);
            return;
        }
    }
    return;
}

uint LIBCAMERA_CmdqBufModeRegWMaskMulti(uint nDevId, IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, ushort u16Size)
{
    u32 u32Val;
    u32 u32Val2;
    void *pVal;
    u32 u32Val3;
    u32 u32Val4;

    u32Val4 = (u32)u16Size;
    if (nDevId == 0)
    {
        u32Val2 = 0;
        if (g_stCommonIspDev[0].hIspCmdqBufPoolHnd != (BufPoolHandle)0)
        {
            u32Val3 = g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                          [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] +
                      u32Val4;
            if (u32Val3 < g_stCommonIspDev[0].u32IspCmdqBufPoolUnitSize >> 3)
            {
                pVal = BufGetVirtAddr(g_stCommonIspDev[0].hIspCmdqBufWorkingHnd
                                          [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex]);
                CamOsMemcpy((void *)((int)pVal +
                                     g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                                             [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] *
                                         8),
                            pMultiCmdBufAddr, u32Val4 << 3);
                u32Val = g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex;
                g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                    [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] =
                    g_stCommonIspDev[0].u32IspCmdqBufWorkingWriteIndex
                        [g_stCommonIspDev[0].u32IspCmdqBufWorkingHndIndex] +
                    u32Val4;
                g_stCommonIspDev[0].bIspCmdqBufWorkingDirtyStatus[u32Val] = 0x01;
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

int LIBCAMERA_CameraIspAlgoGetAeHdrMode(MS_U8 *pu8hdr_mode)
{
    *pu8hdr_mode = 0;
    return 0;
}

int CameraGetHISTO_Source(u32 nDevId, int nCh, MS_CAM_HISTO_SOURCE_e *pdata)
{
    int s32Val;
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pdata != (MS_CAM_HISTO_SOURCE_e *)0)) &&
        (pVal != (CommonIspChData_t *)0))
    {
        s32Val = 0;
        *pdata = (u32) * (u8 *)&(pVal->_stIspCfgAttr).histoSource;
    }
    else
    {
        s32Val = nCh;
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pVal);
        s32Val = -1;
    }
    return s32Val;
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

void _LIBCAMERA_IspMidMemUnmap(void *pVirtAddr)
{
    CamOsMemUnmap(pVirtAddr, 0);
    return;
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
    return;
}

void CameraOS_MutexUnlock(u32 nDevId)
{
    if (g_Ispmid_globallock_Inited[nDevId] != 0)
    {
        CamOsMutexUnlock(&g_stCommonIspDev[nDevId].stIspMutexLock);
        return;
    }
    return;
}

void LIBCAMERA_IspMidEarlyInit(void)
{
    DRV_ISP_HANDLE handle;
    int s32Val;
    u32 *pu32Val;

    ISPMID_DBG("[%s] ==================== >>>>>>>>>>\n", __FUNCTION__);
    CamOsMemset(g_u32Wdma2IspDevIdMap, 0, 12);
    CamOsMemset(&g_stCommonIspSysInfo, 0, 0x60);
    CamOsMemset(g_stCommonIspDev, 0, 600);
    CamOsMutexInit(&g_stCommonIspDev[0].stIspMutexLock);
    g_Ispmid_globallock_Inited[0] = 1;
    g_stCommonIspDev[0].hProcFrameQueueHnd = IspFrameCtxtRingBufCreate(0x60, 0x100);
    g_stCommonIspDev[0]._stIspMemAlloc.alloc = _LIBCAMERA_IspMidMemAlloc;
    g_stCommonIspDev[0]._stIspMemAlloc.free = _LIBCAMERA_IspMidMemFree;
    g_stCommonIspDev[0]._stIspMemAlloc.map = _LIBCAMERA_IspMidMemMap;
    g_stCommonIspDev[0]._stIspMemAlloc.unmap = _LIBCAMERA_IspMidMemUnmap;
    g_stCommonIspDev[0]._stIspMemAlloc.flush_cache = _LIBCAMERA_IspMidMemFlushCache;
    s32Val = 0;
    pu32Val = g_stCommonIspDev[0]._uIspCtrlFlags;
    do
    {
        s32Val++;
        *pu32Val = 0x7f;
        pu32Val++;
    } while (s32Val != 0x20);
    handle = DRV_ISP_GetHandle(0);
    DRV_ISP_PowerOff(0, handle, 0);
    _LIBCAMERA_IspMidReadChipInfo();
    return;
}

void LIBCAMERA_IspMidFinalRelease(void)
{
    IspFrameCtxtRingBufRelease(g_stCommonIspDev[0].hProcFrameQueueHnd);
    CamOsMutexDestroy(&g_stCommonIspDev[0].stIspMutexLock);
    g_Ispmid_globallock_Inited[0] = 0;
    CamOsMemset(g_u32Wdma2IspDevIdMap, 0, 12);
    CamOsMemset(&g_stCommonIspSysInfo, 0, 0x60);
    return;
}

int CameraInit(u32 nDevId)
{
    return DRV_ISP_Resume(nDevId);
}



int CameraDeInit(u32 nDevId)
{
    return DRV_ISP_Suspend(nDevId);
}













void LIBCAMERA_CameraIspAlgoDoAwb(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats)
{
    MS_U32 nDevId;
    MS_U32 nIqIdx;

    if (pIspChData == NULL)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("%s, ch data:NULL\n", "LIBCAMERA_CameraIspAlgoDoAwb");
        }
        return;
    }
    nDevId = pIspChData->_uIspDevId;
    nIqIdx = pIspChData->_uIspIqActIndex;
    g_stIspAlgoInputHnd[nDevId].awb.nSize = 84;
    g_stIspAlgoInputHnd[nDevId].awb.nBV = pIspChData->tAe.tAeOutput.i4BVx16384;
    g_stIspAlgoInputHnd[nDevId].awb.CurYx10 = pIspChData->tAe.tAeOutput.CurYx10;
    g_stIspAlgoInputHnd[nDevId].awb.CurRgain = pIspChData->tAwb.tAwbOutput.tGain.nRgain;
    g_stIspAlgoInputHnd[nDevId].awb.CurGgain = pIspChData->tAwb.tAwbOutput.tGain.nGrgain;
    g_stIspAlgoInputHnd[nDevId].awb.CurBgain = pIspChData->tAwb.tAwbOutput.tGain.nBgain;
    g_stIspAlgoInputHnd[nDevId].awb.tBlock.u2BlkNum_x = pIspChData->_stIspCfgAttr.tAwbWin.u2BlkNum_x;
    g_stIspAlgoInputHnd[nDevId].awb.tBlock.u2BlkNum_y = pIspChData->_stIspCfgAttr.tAwbWin.u2BlkNum_y;
    g_stIspAlgoInputHnd[nDevId].awb.tBlock.u2BlkVaild_x = 4;
    g_stIspAlgoInputHnd[nDevId].awb.tBlock.u2BlkVaild_y = 2;
    g_stIspAlgoInputHnd[nDevId].awb.tBlock.u2BlkValidLowLux_x = 10;
    g_stIspAlgoInputHnd[nDevId].awb.tBlock.u2BlkValidLowLux_y = 8;
    g_stIspAlgoInputHnd[nDevId].awb.tCrop.x_start = 1;
    g_stIspAlgoInputHnd[nDevId].awb.tCrop.y_start = 1;
    g_stIspAlgoInputHnd[nDevId].awb.tCrop.width = pIspChData->_stIspCfgAttr.u16IQWidth;
    g_stIspAlgoInputHnd[nDevId].awb.tCrop.height = pIspChData->_stIspCfgAttr.u16IQHeight;
    g_stIspAlgoInputHnd[nDevId].awb.pAwbStatis = ptStats ? ptStats->pAWB : NULL;
    g_stIspAlgoInputHnd[nDevId].awb.tAWBDebug = &pIspChData->tAwb.tAwbDbg;
    g_stIspAlgoInputHnd[nDevId].awb.nFrameCount = pIspChData->_u64IspFrameCount;
    g_stIspAlgoInputHnd[nDevId].awb.nColorToGrayFlag = pIspChData->tIq[nIqIdx].tIqOutput.nColorToGrayFlag;
    g_stIspAlgoInputHnd[nDevId].awb.nGrayToColorFlag = pIspChData->tIq[nIqIdx].tIqOutput.nGrayToColorFlag;
    g_stIspAlgoInputHnd[nDevId].awb.HDRMode = 0;
    g_stIspAlgoInputHnd[nDevId].awb.pAwbStatisShort = NULL;
}

void LIBCAMERA_CameraIspAlgoDoIq(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats)
{
    u16 u16Val;
    u16 u16Val2;
    s64 s64Val;
    MS_BOOL bVal;
    u32 u32Val;
    MS_S32 stMSS32;
    u32 u32Val2;
    ISPAESample_t *pVal;
    u32 u32Val3;
    ISPHistX_t *pVal2;

    if (pIspChData == (CommonIspChData_t *)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ch data:NULL\n", __FUNCTION__);
            return;
        }
    }
    else
    {
        u32Val3 = pIspChData->_uIspDevId;
        u32Val2 = pIspChData->_uIspIqActIndex;
        if (((((0x1fff < (pIspChData->tAwb).tAwbOutput.tGain.nRgain) ||
               (0x1fff < (pIspChData->tAwb).tAwbOutput.tGain.nGrgain)) ||
              (0x1fff < (pIspChData->tAwb).tAwbOutput.tGain.nGbgain)) ||
             (0x1fff < (pIspChData->tAwb).tAwbOutput.tGain.nBgain)) &&
            (u32Val = IspLogGetEn(), u32Val & 1))
        {
            CamOsPrintf("[%s] Gain out of range\n", __FUNCTION__);
        }
        CamOsMemset(&pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg, 0, 0x2c);
        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg.r_gain =
            (u32)(pIspChData->tAwb).tAwbOutput.tGain.nRgain;
        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg.gr_gain =
            (u32)(pIspChData->tAwb).tAwbOutput.tGain.nGrgain;
        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg.gb_gain =
            (u32)(pIspChData->tAwb).tAwbOutput.tGain.nGbgain;
        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg.b_gain =
            (u32)(pIspChData->tAwb).tAwbOutput.tGain.nBgain;
        g_stIspAlgoInputHnd[u32Val3].iq.nSize = 0xa8;
        g_stIspAlgoInputHnd[u32Val3].iq.nFrameCount = (MS_U32)pIspChData->_u64IspFrameCount;
        g_stIspAlgoInputHnd[u32Val3].iq.n1stFrame = (pIspChData->_u32IspPipeAction & 0x1f) >> 4;
        g_stIspAlgoInputHnd[u32Val3].iq.nBV = (pIspChData->tAe).tAeOutput.i4BVx16384;
        g_stIspAlgoInputHnd[u32Val3].iq.nGMBlendRatio = (pIspChData->tAe).tAeOutput.GMBlendRatio;
        g_stIspAlgoInputHnd[u32Val3].iq.nCurHDRRatio[0] = (pIspChData->tAe).tAeOutput.HdrRatio;
        g_stIspAlgoInputHnd[u32Val3].iq.nCurHDRRatio[1] = (pIspChData->tAe).tAeOutput.HdrRatio1;
        g_stIspAlgoInputHnd[u32Val3].iq.nFrameCount = (MS_U32)pIspChData->_u64IspFrameCount;
        s64Val = (u64)(pIspChData->tAe).tAeOutput.IspGain *
                     (u64)(pIspChData->tAe).tAeOutput.SensorGain +
                 0x200;
        g_stIspAlgoInputHnd[u32Val3].iq.nTotalGain =
            (u32)s64Val >> 10 | (int)((u64)s64Val >> 0x20) << 0x16;
        g_stIspAlgoInputHnd[u32Val3].iq.nIspGain = (pIspChData->tAe).tAeOutput.IspGain;
        g_stIspAlgoInputHnd[u32Val3].iq.nIspGainHDR = (pIspChData->tAe).tAeOutput.IspGainHDR;
        g_stIspAlgoInputHnd[u32Val3].iq.nShutter = (pIspChData->tAe).tAeOutput.Shutter;
        stMSS32 = ms_get_temp();
        g_stIspAlgoInputHnd[u32Val3].iq.nSensorTemp = 0x24;
        u16Val = (pIspChData->_stIspCfgAttr).u16IQWidth;
        g_stIspAlgoInputHnd[u32Val3].iq.nColorTemp = (u32)(pIspChData->tAwb).tAwbOutput.nColorTmp;
        u16Val2 = (pIspChData->tAwb).tAwbOutput.tGain.nRgain;
        g_stIspAlgoInputHnd[u32Val3].iq.nCropSizeW = (u32)u16Val;
        u16Val = (pIspChData->_stIspCfgAttr).u16IQHeight;
        g_stIspAlgoInputHnd[u32Val3].iq.nAwbRx1024 = (u32)u16Val2;
        u16Val2 = (pIspChData->tAwb).tAwbOutput.tGain.nGrgain;
        g_stIspAlgoInputHnd[u32Val3].iq.nCropSizeH = (u32)u16Val;
        g_stIspAlgoInputHnd[u32Val3].iq.nAvgBlkX = 0x10;
        g_stIspAlgoInputHnd[u32Val3].iq.nAvgBlkY = 0x10;
        g_stIspAlgoInputHnd[u32Val3].iq.nAwbGx1024 = (u32)u16Val2;
        g_stIspAlgoInputHnd[u32Val3].iq.nAwbBx1024 = (u32)(pIspChData->tAwb).tAwbOutput.tGain.nBgain;
        g_stIspAlgoInputHnd[u32Val3].iq.nWdrRatiox1024 = 0x400;
        g_stIspAlgoInputHnd[u32Val3].iq.nIrindex = 0;
        g_stIspAlgoInputHnd[u32Val3].iq.nDegree = 0;
        g_stIspAlgoInputHnd[u32Val3].iq.nChipTemp = stMSS32;
        if (ptStats == (IspAllStats_t *)0)
        {
            pVal = (ISPAESample_t *)0;
        }
        else
        {
            pVal = ptStats->pAE0;
        }
        g_stIspAlgoInputHnd[u32Val3].iq.tAvgs = pVal;
        pVal2 = (ISPHistX_t *)0;
        if (ptStats != (IspAllStats_t *)0)
        {
            pVal2 = ptStats->pHisto0;
        }
        g_stIspAlgoInputHnd[u32Val3].iq.tHistStatis = pVal2;
        g_stIspAlgoInputHnd[u32Val3].iq.pHdrStats = (ISP_HDR_STATS *)0;
        bVal = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid, pIspChData);
        if ((bVal == 0) || (!(pIspChData->_uIspCtrlFlag & 2)))
        {
            bVal = COMMON_ISP_IsRgbIrType((pIspChData->_stIspCfgAttr).eSnrRgbIrId);
            if (bVal == 0)
            {
                g_stIspAlgoInputHnd[u32Val3].iq.nMode = IQ_MODE_NORMAL;
            }
            else
            {
                g_stIspAlgoInputHnd[u32Val3].iq.nMode = IQ_MODE_RGBIR;
            }
        }
        else
        {
            g_stIspAlgoInputHnd[u32Val3].iq.nMode = IQ_MODE_YUV;
        }
        g_stIspAlgoInputHnd[u32Val3].iq.tIQDebug = &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqDbg;
        g_stIspAlgoInputHnd[u32Val3].iq.pNE0 = &pIspChData->IqNE0;
        g_stIspAlgoInputHnd[u32Val3].iq.pDefog = &pIspChData->Defog;
        g_stIspAlgoInputHnd[u32Val3].iq.pHDRDyn = &pIspChData->stIspIqHdr;
        g_stIspAlgoInputHnd[u32Val3].iq.n3dnrBnRatio2 = pIspChData->_uIsp3dnrBnRatio == 2;
        if ((pIspChData->_uIspCtrlFlag & 3) != 0)
        {
            DoIq(pIspChData->tIq[u32Val2].hIq, &g_stIspAlgoInputHnd[u32Val3].iq,
                 &pIspChData->tIq[u32Val2].tIqOutput);
        }
        g_stIspAlgoInputHnd[u32Val3].iq.nPreHDRRatio[0] = (pIspChData->tAe).tAeOutput.HdrRatio;
        g_stIspAlgoInputHnd[u32Val3].iq.nPreHDRRatio[1] = (pIspChData->tAe).tAeOutput.HdrRatio1;
    }
    return;
}

void LIBCAMERA_CameraIspAlgoDoIqPerFrame(CommonIspChData_t *pIspChData, IspAllStats_t *ptStats)
{
    u16 u16Val;
    u16 u16Val2;
    s64 s64Val;
    MS_BOOL bVal;
    u32 u32Val;
    int s32Val;
    MS_S32 stMSS32;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    ISPAESample_t *pVal;
    u32 u32Val5;
    IqCfgHandle stIqCfgHandle;
    u32 u32Val6;

    if (pIspChData == (CommonIspChData_t *)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            CamOsPrintf("%s, ch data:NULL\n", __FUNCTION__);
            return;
        }
    }
    else
    {
        u32Val4 = pIspChData->_uIspDevId;
        u32Val5 = pIspChData->_uIspIqActIndex;
        if (((((0x1fff < (pIspChData->tAwb).tAwbOutput.tGain.nRgain) ||
               (0x1fff < (pIspChData->tAwb).tAwbOutput.tGain.nGrgain)) ||
              (0x1fff < (pIspChData->tAwb).tAwbOutput.tGain.nGbgain)) ||
             (0x1fff < (pIspChData->tAwb).tAwbOutput.tGain.nBgain)) &&
            (u32Val = IspLogGetEn(), u32Val & 1))
        {
            CamOsPrintf("[%s] Gain out of range\n", __FUNCTION__);
        }
        stIqCfgHandle = pIspChData->tIq[u32Val5].hIq;
        CamOsMemset(&pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg, 0, 0x2c);
        if (((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.bEnable == 0)
        {
            pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg.r_gain =
                (u32)(pIspChData->tAwb).tAwbOutput.tGain.nRgain;
            pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg.gr_gain =
                (u32)(pIspChData->tAwb).tAwbOutput.tGain.nGrgain;
            pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg.gb_gain =
                (u32)(pIspChData->tAwb).tAwbOutput.tGain.nGbgain;
            pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg.b_gain =
                (u32)(pIspChData->tAwb).tAwbOutput.tGain.nBgain;
        }
        else
        {
            s32Val = ((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.u32YCompensate;
            u32Val6 = ((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.u16Rgain;
            u32Val3 = ((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.u16Grgain;
            u32Val2 = ((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.u16Gbgain;
            u32Val = ((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.u16Bgain;
            if (((0x7fffff < s32Val * u32Val6) || (0x7fffff < s32Val * u32Val3)) ||
                ((0x7fffff < s32Val * u32Val2 || (0x7fffff < s32Val * u32Val))))
            {
                if (u32Val3 < u32Val6)
                {
                    u32Val3 = u32Val6;
                }
                if (u32Val3 < u32Val2)
                {
                    u32Val3 = u32Val2;
                }
                if (u32Val < u32Val3)
                {
                    u32Val = u32Val3;
                }
                s32Val = ((0x7ffc00) / (u32Val));
            }
            pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg.r_gain = s32Val * u32Val6 >> 10;
            pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg.gr_gain =
                s32Val * ((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.u16Grgain >> 10;
            pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg.gb_gain =
                s32Val * ((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.u16Gbgain >> 10;
            pIspChData->tIq[u32Val5].tIqOutput.tIsp.Shd.wbg.b_gain =
                ((iq_handle_t *)stIqCfgHandle)->IQAPI20.AWBALIGN.u16Bgain * s32Val >> 10;
        }
        g_stIspAlgoInputHnd[u32Val4].iq.nSize = 0xa8;
        g_stIspAlgoInputHnd[u32Val4].iq.nBV = (pIspChData->tAe).tAeOutput.i4BVx16384;
        g_stIspAlgoInputHnd[u32Val4].iq.nGMBlendRatio = (pIspChData->tAe).tAeOutput.GMBlendRatio;
        g_stIspAlgoInputHnd[u32Val4].iq.nCurHDRRatio[0] = (pIspChData->tAe).tAeOutput.HdrRatio;
        g_stIspAlgoInputHnd[u32Val4].iq.nCurHDRRatio[1] = (pIspChData->tAe).tAeOutput.HdrRatio1;
        g_stIspAlgoInputHnd[u32Val4].iq.nFrameCount = (MS_U32)pIspChData->_u64IspFrameCount;
        g_stIspAlgoInputHnd[u32Val4].iq.n1stFrame = (pIspChData->_u32IspPipeAction & 0x1f) >> 4;
        s64Val = (u64)(pIspChData->tAe).tAeOutput.IspGain *
                     (u64)(pIspChData->tAe).tAeOutput.SensorGain +
                 0x200;
        g_stIspAlgoInputHnd[u32Val4].iq.nTotalGain =
            (u32)s64Val >> 10 | (int)((u64)s64Val >> 0x20) << 0x16;
        g_stIspAlgoInputHnd[u32Val4].iq.nIspGain = (pIspChData->tAe).tAeOutput.IspGain;
        g_stIspAlgoInputHnd[u32Val4].iq.nIspGainHDR = (pIspChData->tAe).tAeOutput.IspGainHDR;
        g_stIspAlgoInputHnd[u32Val4].iq.nShutter = (pIspChData->tAe).tAeOutput.Shutter;
        stMSS32 = ms_get_temp();
        g_stIspAlgoInputHnd[u32Val4].iq.nSensorTemp = 0x24;
        u16Val = (pIspChData->_stIspCfgAttr).u16IQWidth;
        g_stIspAlgoInputHnd[u32Val4].iq.nColorTemp = (u32)(pIspChData->tAwb).tAwbOutput.nColorTmp;
        u16Val2 = (pIspChData->tAwb).tAwbOutput.tGain.nRgain;
        g_stIspAlgoInputHnd[u32Val4].iq.nCropSizeW = (u32)u16Val;
        u16Val = (pIspChData->_stIspCfgAttr).u16IQHeight;
        g_stIspAlgoInputHnd[u32Val4].iq.nAwbRx1024 = (u32)u16Val2;
        u16Val2 = (pIspChData->tAwb).tAwbOutput.tGain.nGrgain;
        g_stIspAlgoInputHnd[u32Val4].iq.nCropSizeH = (u32)u16Val;
        g_stIspAlgoInputHnd[u32Val4].iq.nAvgBlkX = 0x10;
        g_stIspAlgoInputHnd[u32Val4].iq.nAvgBlkY = 0x10;
        g_stIspAlgoInputHnd[u32Val4].iq.nAwbGx1024 = (u32)u16Val2;
        g_stIspAlgoInputHnd[u32Val4].iq.nAwbBx1024 = (u32)(pIspChData->tAwb).tAwbOutput.tGain.nBgain;
        g_stIspAlgoInputHnd[u32Val4].iq.nWdrRatiox1024 = 0x400;
        g_stIspAlgoInputHnd[u32Val4].iq.nIrindex = 0;
        g_stIspAlgoInputHnd[u32Val4].iq.nDegree = 0;
        g_stIspAlgoInputHnd[u32Val4].iq.nChipTemp = stMSS32;
        pVal = (ISPAESample_t *)0;
        if (ptStats != (IspAllStats_t *)0)
        {
            pVal = ptStats->pAE0;
        }
        g_stIspAlgoInputHnd[u32Val4].iq.tAvgs = pVal;
        g_stIspAlgoInputHnd[u32Val4].iq.pHdrStats = (ISP_HDR_STATS *)0;
        bVal = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid, pIspChData);
        if ((bVal == 0) || (!(pIspChData->_uIspCtrlFlag & 2)))
        {
            bVal = COMMON_ISP_IsRgbIrType((pIspChData->_stIspCfgAttr).eSnrRgbIrId);
            if (bVal == 0)
            {
                g_stIspAlgoInputHnd[u32Val4].iq.nMode = IQ_MODE_NORMAL;
            }
            else
            {
                g_stIspAlgoInputHnd[u32Val4].iq.nMode = IQ_MODE_RGBIR;
            }
        }
        else
        {
            g_stIspAlgoInputHnd[u32Val4].iq.nMode = IQ_MODE_YUV;
        }
        g_stIspAlgoInputHnd[u32Val4].iq.tIQDebug = &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqDbg;
        g_stIspAlgoInputHnd[u32Val4].iq.pNE0 = &pIspChData->IqNE0;
        g_stIspAlgoInputHnd[u32Val4].iq.pDefog = &pIspChData->Defog;
        g_stIspAlgoInputHnd[u32Val4].iq.pHDRDyn = &pIspChData->stIspIqHdr;
        g_stIspAlgoInputHnd[u32Val4].iq.n3dnrBnRatio2 = pIspChData->_uIsp3dnrBnRatio == 2;
        if ((pIspChData->_uIspCtrlFlag & 3) != 0)
        {
            DoIqPerFrame(pIspChData->tIq[u32Val5].hIq, &g_stIspAlgoInputHnd[u32Val4].iq,
                         &pIspChData->tIq[u32Val5].tIqOutput);
        }
        g_stIspAlgoInputHnd[u32Val4].iq.nPreHDRRatio[0] = (pIspChData->tAe).tAeOutput.HdrRatio;
        g_stIspAlgoInputHnd[u32Val4].iq.nPreHDRRatio[1] = (pIspChData->tAe).tAeOutput.HdrRatio1;
    }
    return;
}









int LIBCAMERA_ImageStoreEnable(u32 nDevId, u32 nCh, MS_CAM_ISP_OUT_IMAGE *data)
{
    CommonIspChData_t *pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];

    if (nDevId != 0 || nCh >= 32 || pIspChData == NULL)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_ImageStoreEnable", nDevId, nCh, pIspChData);
        }
        return -1;
    }
    if (IspLogGetEn() & 1)
    {
        CamOsPrintf("[%s] node:%d, enable:%d, addr:0x%llx\n", "LIBCAMERA_ImageStoreEnable", pIspChData->stCaptureInfo.u32Node,
                    data->u32enable, pIspChData->stCaptureInfo.u64PhysicalAddr);
    }
    if (data->u32enable == 1)
    {
        pIspChData->stCaptureInfo.bEnable = 1;
        pIspChData->stCaptureInfo.bStarted = 0;
        pIspChData->stCaptureInfo.u32Node = data->u32Node;
        pIspChData->stCaptureInfo.u64PhysicalAddr = data->u64physical_address;
    }
    else
    {
        pIspChData->stCaptureInfo.bEnable = 0;
        pIspChData->stCaptureInfo.bStarted = 0;
        pIspChData->stCaptureInfo.u32Node = 0;
        pIspChData->stCaptureInfo.u64PhysicalAddr = 0;
    }
    return 0;
}

int LIBCAMERA_ConfigCaptureStart(CommonIspChData_t *pIspChData)
{
    CameraRawStoreCfg_t tRawStoreCfg;

    memset(&tRawStoreCfg, 0, sizeof(tRawStoreCfg));
    if (pIspChData == NULL || !pIspChData->stCaptureInfo.bEnable)
    {
        return 0;
    }
    if (pIspChData->stCaptureInfo.u64PhysicalAddr == 0 || pIspChData->stCaptureInfo.bStarted == 1)
    {
        return 0;
    }
    tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
    tRawStoreCfg.nWidth = pIspChData->_stIspCfgAttr.tCrop.w;
    tRawStoreCfg.nHeight = pIspChData->_stIspCfgAttr.tCrop.h;
    tRawStoreCfg.nPitch[0] = tRawStoreCfg.nWidth * 2;
    tRawStoreCfg.nPitch[1] = tRawStoreCfg.nPitch[0];
    tRawStoreCfg.nPhysAddr[0] = pIspChData->stCaptureInfo.u64PhysicalAddr;
    tRawStoreCfg.nPhysAddr[1] = pIspChData->stCaptureInfo.u64PhysicalAddr;
    tRawStoreCfg.u16DmaEn = pIspChData->stCaptureInfo.bEnable;
    tRawStoreCfg.u16CropEn = pIspChData->stCaptureInfo.bEnable;
    tRawStoreCfg.nIsRawStoreAutoMode = 1;
    tRawStoreCfg.tExtWdmaCrop.width = tRawStoreCfg.nWidth;
    tRawStoreCfg.tExtWdmaCrop.height = tRawStoreCfg.nHeight;
    LIBCAMERA_CameraIspRawStoreConfig(pIspChData->_uIspDevId, eRawStoreNode_P0HEAD, &tRawStoreCfg);
    HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 14, 0x227);
    pIspChData->stCaptureInfo.bStarted = 1;
    ISPMID_DBG("[%s] frame id:%llu, cap fence id:0x%x\n", __FUNCTION__, pIspChData->_u64IspFrameCount, HalIspGetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 14));
    return 0;
}

int LIBCAMERA_ConfigCaptureEnd(CommonIspChData_t *pIspChData)
{
    if (pIspChData == NULL || !pIspChData->stCaptureInfo.bEnable || !pIspChData->stCaptureInfo.bStarted || pIspChData->stCaptureInfo.u64PhysicalAddr == 0)
    {
        return 0;
    }
    DRV_ISP_DMA_RawStorePipeDisable(DRV_ISP_GetHandle(pIspChData->_uIspDevId), 0);
    HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 14, 0);
    pIspChData->stCaptureInfo.u32Node = 0;
    pIspChData->stCaptureInfo.u64PhysicalAddr = 0;
    pIspChData->stCaptureInfo.bEnable = 0;
    pIspChData->stCaptureInfo.bStarted = 0;
    ISPMID_DBG("[%s] frame id:%llu, cap fence id:0x%x\n", __FUNCTION__, pIspChData->_u64IspFrameCount, HalIspGetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 14));
    return 0;
}

int LIBCAMERA_CameraIspAlgoLoadIqFile(u32 nDevId, void **hnd)
{
    ss_phys_addr_t nIqBufPhys;
    MS_U32 nIqBufSize;
    MS_U32 nIqBufAlignSize;
    MS_U32 *pIqBuf;
    int nRetFileSize = 0;
    MS_U32 nCheckSum = 0;
    int nRet;

    if (hnd == NULL)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("%s, line:%d error!\n", "LIBCAMERA_CameraIspAlgoLoadIqFile", 0x12c9);
        }
        return -1;
    }
    Cfg_InitDbgBuf(hnd);
    nIqBufSize = Cfg_GetDbgBufSize(*hnd);
    nIqBufAlignSize = (int)(nIqBufSize + 63) / 64 * 64;
    nIqBufPhys = CamOsContiguousMemAlloc(nIqBufAlignSize);
    if (nIqBufPhys == 0)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("%s alloc nIqBufPhys failed!\n", "LIBCAMERA_CameraIspAlgoLoadIqFile");
        }
        return -1;
    }
    pIqBuf = CamOsMemMap(nIqBufPhys, nIqBufAlignSize, 0);
    if (pIqBuf != NULL)
    {
        nRetFileSize = LIBCAMERA_MODULE_CameraReadIqData(nDevId, pIqBuf, nIqBufSize);
        CamOsPrintf("%s FileSize:%d\n", "LIBCAMERA_CameraIspAlgoLoadIqFile", nRetFileSize);
        if (nRetFileSize <= 0)
        {
            nRetFileSize = IspAlgoReadIqBinH(pIqBuf, nIqBufSize);
            if (IspLogGetEn() & 1)
            {
                CamOsPrintf("Load default iq size = %d, GetDbgBufSize = %d\n", nRetFileSize, nIqBufSize);
            }
        }
        nCheckSum = cfg_InitBinInfo(*hnd, pIqBuf);
        if (*pIqBuf != nCheckSum)
        {
            nRetFileSize = IspAlgoReadIqBinH(pIqBuf, nIqBufSize);
            nCheckSum = cfg_InitBinInfo(*hnd, pIqBuf);
        }
    }
    if (*pIqBuf != nCheckSum)
    {
        nRetFileSize = IspAlgoReadIqBinH(pIqBuf, nIqBufSize);
        nCheckSum = cfg_InitBinInfo(*hnd, pIqBuf);
    }
    if (pIqBuf == NULL || nRetFileSize <= 0 || *pIqBuf != nCheckSum)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("%s, error!nRetFileSize = %d, checksum = 0x%x, *pIqBuf = 0x%x\n", "LIBCAMERA_CameraIspAlgoLoadIqFile", nRetFileSize,
                        nCheckSum, *pIqBuf);
        }
        nRet = -1;
    }
    else
    {
        nRet = 0;
    }
    CamOsMemUnmap(pIqBuf, nIqBufAlignSize);
    CamOsContiguousMemRelease(nIqBufPhys);
    return nRet;
}











u32 LIBCAMERA_CameraIspGetHistDelayIndex(int param_1, int param_2, int *param_3)
{
    IqCfgHandle stIqCfgHandle;
    int s32Val;
    CommonIspChData_t *pVal;
    char *pcVal;

    pVal = g_stCommonIspDev[param_1]._pIspChDatas[param_2];
    if (((pVal != (CommonIspChData_t *)0) &&
         (pVal->tIq + pVal->_uIspIqActIndex != (IqInfo_t *)0)) &&
        (stIqCfgHandle = pVal->tIq[pVal->_uIspIqActIndex].hIq, stIqCfgHandle != (IqCfgHandle)0))
    {
        s32Val = 0;
        pcVal = (char *)((int)stIqCfgHandle + *(int *)((int)stIqCfgHandle + 0x54c90) * 0x9a + 0x372ea);
        do
        {
            if (*pcVal != 0)
            {
                *param_3 = s32Val;
                return 0;
            }
            s32Val++;
            pcVal++;
        } while (s32Val != 0x10);
    }
    return -1;
}

int LIBCAMERA_CameraIspGetAeCurStatus(u32 nDevId, int nCh, CusAEInfo_t *pStatus)
{
    MS_BOOL bVal;
    u32 u32Val;
    int s32Val;
    char *szFmt;
    u32 u32Val2;
    MI_U32 stU32;
    CommonIspChData_t *pChData;
    MI_U32 stU32s[2];

    pChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    stU32s[0] = 0;
    if (((nCh < 0x20) && (pChData != (CommonIspChData_t *)0)) && (pStatus != (CusAEInfo_t *)0))
    {
        if ((pChData->_uIspCtrlFlag & 0x10) != 0)
        {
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
            pStatus->AvgBlkX = (u32)(pChData->_stIspCfgAttr).tAeWin.u2BlkNum_x;
            pStatus->AvgBlkY = (u32)(pChData->_stIspCfgAttr).tAeWin.u2BlkNum_y;
            pStatus->Shutter = (pChData->tAe).tAeOutput.Shutter;
            pStatus->SensorGain = (pChData->tAe).tAeOutput.SensorGain;
            pStatus->IspGain = (pChData->tAe).tAeOutput.IspGain;
            pStatus->ShutterHDRShort = (pChData->tAe).tAeOutput.ShutterHDR;
            pStatus->SensorGainHDRShort = (pChData->tAe).tAeOutput.SensorGainHDR;
            pStatus->IspGainHDRShort = (pChData->tAe).tAeOutput.IspGainHDR;
            pStatus->PreAvgY = (pChData->tAe).tAeOutput.AvgYx10;
            pStatus->FNx10 = (u32)(pChData->tAe).tAeOutput.FNx10;
            bVal = COMMON_ISP_SensorBindExist(pChData->_uIspSensorBindId);
            if (bVal == 0x01)
            {
                s32Val = COMMON_ISP_GetSensorFPS(pChData->_uIspSensorBindId, stU32s);
                if (s32Val != 1)
                {
                    ISPMID_DBG("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
                    u32Val = IspLogGetEn();
                    if (u32Val & 1)
                    {
                        pChData = (CommonIspChData_t *)pChData->_uIspSensorBindId;
                        nDevId = 0x19e9;
                        szFmt = "%s, line:%d DRV_SENSOR_IF_GetFPS error (Channel, SensorPadID) = (%d, %d)!\n";
                        goto next;
                    }
                    goto next2;
                }
                pStatus->CurFPS = stU32s[0];
            }
            LIBCAMERA_CameraIspAlgoGetAeHdrMode(&pStatus->HDRCtlMode);
            stU32 = (pChData->tAe).tAeOutput.CurYx10;
            *(u8 *)&pStatus->nChSync3AType = 0;
            *(u8 *)((int)&pStatus->nChSync3AType + 1) = 0;
            pStatus->PreWeightY = stU32;
            *(u8 *)((int)&pStatus->nChSync3AType + 2) = 0;
            *(u8 *)((int)&pStatus->nChSync3AType + 3) = 0;
            pStatus->nGroupSyncChNum = 0;
            *(u8 *)&pStatus->nAeStatsPostProcessing = 0;
            *(u8 *)((int)&pStatus->nAeStatsPostProcessing + 1) = 0;
            *(u8 *)((int)&pStatus->nAeStatsPostProcessing + 2) = 0;
            *(u8 *)((int)&pStatus->nAeStatsPostProcessing + 3) = 0;
            u32Val2 = _IspGetDelayValidStatsFrame(pChData);
            pStatus->u32SensorDelayValidStatsFrame = u32Val2;
        }
        s32Val = 0;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            szFmt = "[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n";
        next:
            CamOsPrintf(szFmt, __FUNCTION__, nDevId, nCh, pChData);
        }
    next2:
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspSetAeParam(u32 nDevId, int nCh, CusAEResult_t *pInput)
{
    u64 u64Val;
    s64 s64Val;
    u64 u64Val2;
    MS_BOOL bVal;
    u32 u32Val;
    int s32Val;
    MS_U32 nVifCh;
    MS_U32 nSensorID;
    u32 u32Val2;
    CommonIspChData_t *pIspChData;
    int s32Val2;
    u32 u32Val3;
    u32 u32Val4;
    MS_BOOL bVal2;
    u64 u64Val3;

    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (((nCh < 0x20) && (pIspChData != (CommonIspChData_t *)0)) && (pInput != (CusAEResult_t *)0))
    {
        s32Val = 0;
        if (((pIspChData->_uIspCtrlFlag & 0x10) != 0) &&
            (s32Val = 0, (pIspChData->_uIspCus3aFlag & 0x10) != 0))
        {
            if (pIspChData->_bIspChnEn == 0)
            {
                ISPMID_DBG("[%s]Early update s:%d,g:%d\n", __FUNCTION__, pInput->Shutter, pInput->SensorGain);
                (pIspChData->tAe).tAeOutput.Shutter = pInput->Shutter;
                (pIspChData->tAe).tAeOutput.SensorGain = pInput->SensorGain;
            }
            else
            {
                nVifCh = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
                s32Val = 0;
                if (pInput->Change != 0)
                {
                    bVal = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
                    if (bVal == 0x01)
                    {
                        u32Val = pInput->Shutter;
                        if ((pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE) && (pInput->Change == 2))
                        {
                            u64Val = (u64)pInput->SensorGain * (u64)u32Val;
                            s64Val = (u64Val & -1) * (u64)pInput->IspGain;
                            u32Val3 = (u32)s64Val;
                            u32Val4 = pInput->IspGain * (int)(u64Val >> 0x20) + (int)((u64)s64Val >> 0x20);
                            u32Val2 = (pIspChData->tAe).tAeOutput.IspGain;
                            u64Val = (u64)(pIspChData->tAe).tAeOutput.SensorGain *
                                     (u64)(pIspChData->tAe).tAeOutput.Shutter;
                            u64Val2 = (u64Val & -1) * (u64)u32Val2;
                            s32Val2 = u32Val2 * (int)(u64Val >> 0x20) + (int)(u64Val2 >> 0x20);
                            s64Val = (u64Val2 & -1) * 0x7d;
                            u64Val3 = (((int)s64Val) / (s32Val2 * 0x7d + (int)((u64)s64Val >> 0x20)));
                            u32Val2 = (u32)((u64)u64Val3 >> 0x20);
                            bVal2 = u32Val4 <= u32Val2;
                            if (u32Val2 == u32Val4)
                            {
                                bVal2 = u32Val3 <= (u32)u64Val3;
                            }
                            s32Val = 1;
                            if (bVal2)
                            {
                                s64Val = (u64Val2 & -1) * 0x4b;
                                u64Val3 = (((int)s64Val) / (s32Val2 * 0x4b + (int)((u64)s64Val >> 0x20)));
                                u32Val2 = (u32)((u64)u64Val3 >> 0x20);
                                bVal2 = u32Val2 <= u32Val4;
                                if (u32Val4 == u32Val2)
                                {
                                    bVal2 = (u32)u64Val3 <= u32Val3;
                                }
                                if (bVal2)
                                {
                                    s32Val = 0;
                                }
                                else
                                {
                                    s32Val = 1;
                                }
                            }
                        }
                        else
                        {
                            s32Val = 0;
                        }
                        (pIspChData->tAe).tAeOutput.Shutter = u32Val;
                        (pIspChData->tAe).tAeOutput.SensorGain = pInput->SensorGain;
                        (pIspChData->tAe).tAeOutput.ShutterHDR = pInput->ShutterHdrShort;
                        (pIspChData->tAe).tAeOutput.SensorGainHDR = pInput->SensorGainHdrShort;
                    }
                    else
                    {
                        s32Val = 0;
                    }
                    nSensorID = pIspChData->_uIspSensorBindId;
                    (pIspChData->tAe).tAeOutput.IspGain = pInput->IspGain;
                    (pIspChData->tAe).tAeOutput.IspGainHDR = pInput->IspGainHdrShort;
                    (pIspChData->tAe).tAeOutput.i4BVx16384 = pInput->i4BVx16384;
                    (pIspChData->tAe).tAeOutput.CurYx10 = pInput->AvgY * 10;
                    (pIspChData->tAe).tAeOutput.AvgYx10 = pInput->AvgY * 10;
                    (pIspChData->tAe).tAeOutput.CurY1x10 = pInput->AvgY * 10;
                    (pIspChData->tAe).tAeOutput.AvgY1x10 = pInput->AvgY * 10;
                    (pIspChData->tAe).tAeOutput.IsStable = MS_FALSE;
                    (pIspChData->tAe).tAeOutput.IsReachBoundary = MS_FALSE;
                    (pIspChData->tAe).tAeOutput.HistMaxY = 0;
                    (pIspChData->tAe).tAeOutput.Reserved = 0;
                    (pIspChData->tAe).tAeOutput.Change = pInput->Change;
                    (pIspChData->tAe).tAeOutput.FNx10 = (MS_U16)pInput->FNx10;
                    (pIspChData->tAe).tAeOutput.DebandFPS = pInput->DebandFPS;
                    (pIspChData->tAe).tAeOutput.CurYx10 = pInput->WeightY;
                    (pIspChData->tAe).tAeOutput.GMBlendRatio = pInput->GMBlendRatio;
                    bVal = COMMON_ISP_SensorBindExist(nSensorID);
                    if (bVal == 0x01)
                    {
                        LIBCAMERA_CameraIspSensorShutterGainCompensation(nVifCh, pIspChData);
                    }
                }
                if ((pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE) && (pInput->Change == 2))
                {
                    ISPMID_DBG("%s Mode:%d Change:%d AvgY:%d S:%d G:%d reset3dnr:%d\n", __FUNCTION__, pIspChData->eAeOpMode, pInput->Change, pInput->AvgY, pInput->Shutter, pInput->SensorGain, s32Val);
                    COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId,
                                                 g_stCommonIspDev[pIspChData->_uIspDevId]._pstIspLocalCmdqHnd,
                                                 E_ISP_CMDQ_IF_CB_CMDQ);
                    if (s32Val != 0)
                    {
                        pIspChData->_u64IspFrameCount = 1;
                        pIspChData->_u32IspPipeAction = pIspChData->_u32IspPipeAction & 0xfffffff3 | 0x13;
                        COMMON_ISP_WdrUpdate(pIspChData);
                        COMMON_ISP_3dnrEnable(pIspChData, E_ISP_STATE_RUNTIME);
                        HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 0,
                                              (u16)pIspChData->_u64IspFrameCount);
                    }
                    COMMON_ISP_ProcFrameIQ(pIspChData, E_ISP_STATE_SET_AWB);
                    COMMON_ISP_CmdqBuffKick(pIspChData->_uIspDevId);
                }
                else
                {
                    COMMON_ISP_ProcFrameIQ(pIspChData, E_ISP_STATE_SET_AE);
                }
            }
            s32Val = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", __FUNCTION__, nDevId, nCh, pIspChData);
        s32Val = -1;
    }
    return s32Val;
}

int LIBCAMERA_CameraIspRawStore(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    DRV_ISP_HANDLE hDrvIsp = DRV_ISP_GetHandle(nDevId);
    CommonIspChData_t *pIspChData;
    ISP_EXT_WDMA_ATTR tExtWdmaAttr;
    CameraRawFetchCfg_t tRawFetchCfg;
    u32 nVifCh;
    int nRet;

    if (nDevId != 0 || nSerialCh >= 32)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("[%s, #%d] error!\n", "LIBCAMERA_CameraIspRawStore", 0xe4d);
        }
        return -1;
    }
    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
    if (pIspChData == NULL || !pIspChData->_bIspChnEn)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("[%s, #%d] NULL!\n", "LIBCAMERA_CameraIspRawStore", 0xe55);
        }
        return -1;
    }
    nVifCh = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
    if (eNode != eRawStoreNode_ISP1OUT)
    {
        pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
        if (hDrvIsp == NULL || pIspChData == NULL || !pIspChData->_bIspChnEn)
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
                    nVifCh %= 12;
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
            tExtWdmaAttr.eExtWdmaPath = (WDMA_PATH)8;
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

int LIBCAMERA_CameraIspImageStoreGetResolution(u32 nDevId, u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth)
{
    u32 u32Val;
    CommonIspChData_t *pVal;
    u32 u32Val2;
    MS_U32 stMSU32;
    ISP_DATAPRECISION stISPDATAPRECISION;

    *pu32width = 0;
    *pu32height = 0;
    if (u32channel > 0x1f)
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return -1;
        }
        u32Val2 = 0xfd3;
    next:
        CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, u32Val2);
        return -1;
    }
    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[u32channel];
    if ((pVal == (CommonIspChData_t *)0) || (pVal->_bIspChnEn == 0))
    {
        u32Val = IspLogGetEn();
        if ((u32Val & 2) == 0)
        {
            return -1;
        }
        u32Val2 = 0xfda;
        goto next;
    }
    if (u32Node == 2)
    {
        *pu32width = (pVal->_stIspCfgAttr).tCrop.w;
        stMSU32 = (pVal->_stIspCfgAttr).tCrop.h;
    }
    else
    {
        if (u32Node == 1)
        {
            *pu32width = (pVal->_stIspCfgAttr).tCrop.w;
            *pu32height = (pVal->_stIspCfgAttr).tCrop.h;
            stISPDATAPRECISION = (pVal->_stIspCfgAttr).eIspDataPrecision;
            goto next2;
        }
        *pu32width = (u32)(pVal->_stIspCfgAttr).u16IQWidth;
        stMSU32 = (MS_U32)(pVal->_stIspCfgAttr).u16IQHeight;
    }
    *pu32height = stMSU32;
    stISPDATAPRECISION = ISP_DATAPRECISION_16;
next2:
    *pu32PixelDepth = stISPDATAPRECISION;
    return 0;
}

int LIBCAMERA_CameraIspGetAeInitStatus(u32 nDevId, int nCh, CusAeInitParam_t *pStatus)
{
    CommonIspChData_t *pIspChData;
    SensorPlaneInfo_t tPlaneInfo;
    SensorPlaneInfo_t tPlaneInfoShort;
    MI_U8 bPlaneMode = 0;
    MI_U32 u32Fps = 30000;
    MS_BOOL bSensor = 0;
    u32 nVifCh = 0;

    memset(&tPlaneInfo, 0, sizeof(tPlaneInfo));
    memset(&tPlaneInfoShort, 0, sizeof(tPlaneInfoShort));
    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nCh];
    if (nCh >= 32 || pIspChData == NULL || pStatus == NULL)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("[%s] Fail, nDevId = %u, nCh = %u, pIspChData:%p\n", "LIBCAMERA_CameraIspGetAeInitStatus", nDevId, nCh, pIspChData);
        }
        return -1;
    }
    if (COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId) == 1)
    {
        nVifCh = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
        if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneMode(pIspChData->_uIspSensorBindId, &bPlaneMode) != 0)
        {
            bPlaneMode = 0;
        }
        if (bPlaneMode)
        {
            if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn(nVifCh, &tPlaneInfoShort) != 0)
            {
                return -1;
            }
            if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn(nVifCh + CameraIsp_GetVifHdrChOffset(), &tPlaneInfo) != 0)
            {
                CamOsMemcpy(&tPlaneInfo, &tPlaneInfoShort, sizeof(tPlaneInfo));
            }
        }
        else
        {
            if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn(nVifCh, &tPlaneInfo) != 0)
            {
                return -1;
            }
            CamOsMemcpy(&tPlaneInfoShort, &tPlaneInfo, sizeof(tPlaneInfo));
        }
        if (IspLogGetEn() & 8)
        {
            CamOsPrintf(KERN_WARNING "[%s], short: minG=%d,maxG=%d,minS=%d,maxS=%d,step=%d\n", "LIBCAMERA_CameraIspGetAeInitStatus",
                        tPlaneInfoShort.u32AEGain_min, tPlaneInfoShort.u32AEGain_max, tPlaneInfoShort.u32AEShutter_min,
                        tPlaneInfoShort.u32AEShutter_max, tPlaneInfoShort.u32AEShutter_step);
        }
        if (IspLogGetEn() & 8)
        {
            CamOsPrintf(KERN_WARNING "[%s], long: minG=%d,maxG=%d,minS=%d,maxS=%d,step=%d\n", "LIBCAMERA_CameraIspGetAeInitStatus",
                        tPlaneInfo.u32AEGain_min, tPlaneInfo.u32AEGain_max, tPlaneInfo.u32AEShutter_min, tPlaneInfo.u32AEShutter_max,
                        tPlaneInfo.u32AEShutter_step);
        }
        if (COMMON_ISP_GetSensorFPS(pIspChData->_uIspSensorBindId, &u32Fps) != 1)
        {
            if (IspLogGetEn() & 1)
            {
                CamOsPrintf("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
            }
            if (IspLogGetEn() & 1)
            {
                CamOsPrintf("%s, line:%d DRV_SENSOR_IF_GetFPS error (Channel, SensorPadID) = (%d, %d)!\n", "LIBCAMERA_CameraIspGetAeInitStatus",
                            0x193c, nVifCh, pIspChData->_uIspSensorBindId);
            }
            return -1;
        }
        bSensor = 1;
    }
    CamOsMemset(pStatus, 0, sizeof(CusAeInitParam_t));
    pStatus->Size = sizeof(CusAeInitParam_t);
    pStatus->shutter = 300;
    if (bSensor)
    {
        if (bPlaneMode)
        {
            nVifCh++;
        }
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetUs(nVifCh, &pStatus->shutter);
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetGain(nVifCh, &pStatus->sensor_gain);
        pStatus->shutter_step = tPlaneInfo.u32AEShutter_step;
        pStatus->shutter_min = tPlaneInfo.u32AEShutter_min / 1000;
        pStatus->shutter_max = tPlaneInfo.u32AEShutter_max / 1000;
        pStatus->sensor_gain_min = tPlaneInfo.u32AEGain_min;
        pStatus->sensor_gain_max = tPlaneInfo.u32AEGain_max;
        pStatus->shutterHDRShort_step = tPlaneInfoShort.u32AEShutter_step;
        pStatus->shutterHDRShort_min = tPlaneInfoShort.u32AEShutter_min / 1000;
        pStatus->shutterHDRShort_max = tPlaneInfoShort.u32AEShutter_max / 1000;
        pStatus->sensor_gainHDRShort_min = tPlaneInfoShort.u32AEGain_min;
        pStatus->sensor_gainHDRShort_max = tPlaneInfoShort.u32AEGain_max;
    }
    else
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("\n%s, Sensor is not exist!!!!!! \n", "LIBCAMERA_CameraIspGetAeInitStatus");
        }
        pStatus->shutter_step = 0x39de;
        pStatus->shutter_min = 0x73bc;
        pStatus->sensor_gain_min = 0x400;
        pStatus->shutter_max = 0x13de4355;
        pStatus->sensor_gain = 0x400;
        pStatus->sensor_gain_max = 0x2c400;
        pStatus->shutterHDRShort_step = 0;
        pStatus->shutterHDRShort_min = 0;
        pStatus->shutterHDRShort_max = 0;
        pStatus->sensor_gainHDRShort_min = 0;
        pStatus->sensor_gainHDRShort_max = 0;
    }
    pStatus->isp_gain = 0x400;
    pStatus->isp_gain_max = 0x3fff;
    pStatus->FNx10 = 18;
    pStatus->fps = u32Fps;
    pStatus->AvgBlkX = 128;
    pStatus->AvgBlkY = 90;
    pStatus->u32SensorDelayValidStatsFrame = _IspGetDelayValidStatsFrame(pIspChData);
    return 0;
}

void LIBCAMERA_CameraIspAlgoUnloadIqFile(u32 nDevId, void **hnd)
{
    if (hnd == NULL)
    {
        if (IspLogGetEn() & 2)
        {
            CamOsPrintf("%s, line:%d error!\n", "LIBCAMERA_CameraIspAlgoUnloadIqFile", 0x1312);
        }
        return;
    }
    cfg_ReleaseDBGInfo((ISP_CFG_BUF_HANDLE **)hnd);
}

u16 _LIBCAMERA_IspMidReadResolutionId(void)
{
    return HalIspReadResolutionId();
}

void _LIBCAMERA_IspMidReadChipInfo(void)
{
    CamOsDramInfo(&g_stChipInfo.tDramInfo);
    g_stChipInfo.u32ChipId = CamOsChipId();
    g_stChipInfo.u32ChipRevision = CamOsChipRevision();
    g_stChipInfo.u16ResolutionId = _LIBCAMERA_IspMidReadResolutionId();
}
