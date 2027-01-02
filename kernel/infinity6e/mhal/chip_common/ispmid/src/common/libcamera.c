#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "cam_os_wrapper.h"
#include <linux/uaccess.h>
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/hal/infinity6e/inc/camalgo/iq_apiset.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../mload/drv/inc/mload_common.h"
#include "../../../mload/hal/infinity6e/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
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
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../inc/isp_utility.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/libcamera_private.h"
#include "../../inc/isp_cus3a_sync.h"
#include "../../../ispalgo/hal/infinity6e/pub/mi_isp_iq_datatype.h"
#include "../../../vif/hal/infinity6e/pub/vif_datatype.h"
#include "../../../ispalgo/hal/infinity6e/inc/camalgo/iq_regset.h"

int DrvIsp_IMI_ReservedSize(void);
int DrvIsp_IMI_Enable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En);

#define ISP_LOG_SHADOW 0x10

typedef enum
{
    eCameraIqGroup0_FS = 0,
    eCameraIqGroup0_FE = 1,
    eCameraIqGroup1_FS = 2,
    eCameraIqGroup1_FE = 3,
} CameraIqGroup_e;

typedef enum
{
    E_CAMERA_UPDATE_IQTBL_ISP = 1,
    E_CAMERA_UPDATE_IQTBL_ISP_PERFRAME = 2,
    E_CAMERA_UPDATE_IQTBL_SCL = 4,
    E_CAMERA_UPDATE_IQTBL_MLOAD = 8,
} CameraUpdateIqTbl_e;

typedef struct
{
    MS_U32 u32Shutter;
    MS_U32 u32SensorGain;
    MS_U32 u32ColorTmp;
} IspFrameMetaData_t;

typedef struct
{
    MS_U64 u64FramePTS;
    MS_U32 u32FenceID;
} IspFramePtsData_t;

void CameraIspSetCus3ABypass(int mode, int bypass);
u32 CameraIspGetCus3ABypass(void);
void CameraIspSetHdrRingDivider(u32 nDiv);
u32 CameraIspGetHdrRingDivider(void);
u64 CameraGetCurTime(CamOsTimeDiffUnit_e eUnit);
u8 CameraIsp_MaskVifInput(CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn);
u8 CameraIsp_MaskIspInput(CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn);
u32 CameraIsp_EnableIspRegShadow(CameraMode_e eRunningMode, u32 nPipe, u8 u8En);
void IspMidRegWM(MHAL_CMDQ_CmdqInterface_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uVal, u16 Mask);
u16 IspReadRegWithBankAddr(u32 u32BankAddr);
static MS_BOOL CameraIsp_CheckChipCapability(CameraOpenAttr_t *pAttr);
static u16 _IspMid_GetVpeCmdqFenceId(void);
int CameraIsp_RegisterCallbackAPI(IspMidChData_t *pChData);
int CameraIsp_UnRegisterCallbackAPI(IspMidChData_t *pChData);
u8 IspMid_IsFrameMode(CameraMode_e eMode);
u8 IspMid_IsEnableHdrPipe(CameraMode_e eMode);
u8 IspMid_IsHdrType(CameraHDRType_e eHdrType);
u8 IspMid_IsRGBIRType(SEN_RGBIR eRGBIRID);
u8 IspMid_IsPost3DNR(CameraMode_e eMode, CameraHDRType_e eHdrType);
u8 IspMid_IsYUV(CameraPixelFormat_e ePixelFmt, IspMidChData_t *pChData);
u8 IspMid_IsGamma16to12Enable(CameraMode_e eMode, CameraHDRType_e eHdrType, CameraPixelFormat_e ePixelFmt);
u8 IspMid_IsSensorBindExist(u32 nSensorID);
u8 IspMid_IsSync3AMode(IspMidChData_t *pChData);
u8 IspMid_GetSync3AChannel(u32 nMasterSyncCh, IspMidChData_t *pMasterSyncChData, u32 *pTotalSlaveChNum, u32 *pSlaveSyncCh);
u8 IspMid_IsHdrDivideMode(IspMidChData_t *pChData);
u8 IspMid_IsHdrLefFrame(IspMidChData_t *pChData);
static void CameraSwitchToNextIqIndex(IspMidChData_t *pChData);
static void CameraSwitchToNextIqPerFrameIndex(IspMidChData_t *pChData);
static void _IspIqApplyShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, MS_BOOL bLoadAll, HalIspRegShadowPerFrame_t *pShdPerFrame);
static void _CameraIsp_ApplyIQ(IspMidHandle_t *pIspMidHandler, u32 nChIndex, CameraIqGroup_e eIqGroup, u32 utIq_index, u32 utIqPerFrame_index);
void Camera3DNR_GetConfigByLevel(u32 n3DnrLevel, u32 *pnDnrEngineToEnableNum, Isp3DNRCompressLevel_e *ptDnrEngineBitDepth);
static void Camera3DNR_SoftwareResetFor1stFrame(u32 u323dnr_level);
void Camera3DNR_Enable(u32 n3DnrLevel);
u8 Camera3DNR_BlockWidth(u8 u8DramID, IspDNRDramRowMode_e RowMode, Isp3DNRCompressLevel_e BitDepth, u32 width);
int Camera3DNR_AllocateBuffer(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, CameraMemAlloctor_t *ptMemAlloc, u32 n3DnrLevel);
int Camera3DNR_ReleaseBuffer(IspMidChData_t *pChData);
void Camera3DNR_Init(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, u32 n3DnrLevel);
void Camera3DNR_DeInit(IspMidChData_t *pChData);
int CameraIsp_StatisticsAllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_StatisticsReleaseBuffer(IspMidChData_t *pChData);
int CameraMload_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraMload_DeInit(IspMidChData_t *pChData);
void CameraIsp_3A_FrameCntInit(IspMidChData_t *pChData, u32 nSerialCh);
int CameraIspAlgo_GetAeHdrModeBySensorGainShutter(u32 u32ae_gain_ctl_num, u32 u32ae_shutter_ctl_num, MS_U8 eRunningMode, MS_U8 *pu8hdr_mode);
int CameraIspAlgo_DoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param);
int CameraIspAlgo_DoHdrLinearAeConversion(u32 nVifCh, CameraMode_e eMode, IspMidChData_t *pChData, SensorShutterInfo_t *ptSensorShutterInfo, u32 nSnrGainMin, u32 nSnrGainMax);
void CameraIspAlgo_3A_IQ_Init(IspMidChData_t *pChData, u32 nSerialCh, SensorShutterInfo_t *pShutterInfo, u32 GainMinInfo, u32 GainMaxInfo, u32 IspGainMax, u32 nFps, u16 IQWidth, u16 IQHeight, u16 Rgain, u16 Ggain, u16 Bgain);
void CameraIspAlgo_3A_IQ_DeInit(IspMidChData_t *pChData);
void CameraIspAlgo_SnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
void CameraIspAlgo_RoseSnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
void CameraIspAlgo_IQ_SizeConfig(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_StatisticInit(IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_StatisticDeInit(void);
static int CameraIspAlgo_WDR_AllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, u32 nWidth, u32 nHeight);
static int CameraIspAlgo_WDR_ReleaseBuffer(IspMidChData_t *pChData);
static void CameraIspAlgo_WDR_Init(IspMidChData_t *pChData, u32 nWidth, u32 nHeight);
void CameraIspAlgo_WDR_DeInit(IspMidChData_t *pChData);
void CameraIspAlgo_3A_IQ_Config(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_IQ_LoadApiBin(u32 nSerialCh);
void CameraIspAlgo_DoAe(ISP_DRV_HANDLE isp_drv_handle, IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_DoAwb(IspMidChData_t *pChData, IspAllStats_t *ptStats);
static void CameraISP_SyncIqDirtyShd(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx);
static void CameraISP_UpdateIqDirtyShd(IspMidChData_t *pChData);
static void CameraISP_UpdateIqShdPerFrame(IspMidChData_t *pChData);
static void CameraISP_UpdateIqTableISP(IqInfo_t *pIqDst, IqInfo_t *pIqSrc);
static void CameraISP_UpdateIqTableSCL(IqInfo_t *pIqDst, IqInfo_t *pIqSrc);
static void CameraISP_UpdateIqTableMload(IqInfo_t *pIqDst, IqInfo_t *pIqSrc);
static void CameraISP_UpdateIqTable(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx);
void CameraIspAlgo_DoIq(IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_DoIqPerFrame(IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_RefreshIqGainData(IspMidChData_t *pChData);
int CameraTimeDiff(CameraTimeInfo_t *ptStart, CameraTimeInfo_t *ptEnd, CamOsTimeDiffUnit_e eUnit);
void CameraIspAlgo_UpdateIQ(IspMidChData_t *pChData, IspAllStats_t *ptStats, u32 u32FrameNum);
void CameraIsp_SensorShutterGainCompensation(u32 nVifCh, IspMidChData_t *pChData);
void IspMidWqApplyIqShadow(void *pParam);
IspMidWorkResult_e CameraIsp_AddIqShadowWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, CameraIqGroup_e eCameraShadowGroup);
void IspMidWqApplyDGain(void *pParam);
static void IspMidWqApplyDGainBypassMode(void *pParam);
void IspWqIspApplyAeOutputParam(void *pParam);
IspMidWorkResult_e CameraIsp_AddDGainWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff);
void CameraISP_AddDGainBypassModeWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff);
void IspMidWqSetSensorShutter(void *pParam);
void IspMidWqSetSensorGain(void *pParam);
IspMidWorkResult_e CameraIsp_AddSensorShutterGainWorkQueue(u32 nVifCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff);
void CameraISP_AddAeOutputParamWorkQueue(u32 nChSerialNum, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff);
void CameraIsp_SensorAeNotify(u32 nVifCh, IspMidChData_t *pChData, SensorNotifyType_e eNofityFrameType);
void CameraIspAlgo_AWB_SwitchSourceHdrPipe(u32 nSerialCh, IspMidChData_t *pChData);
static void SensorFrameDoneProc(void *pData, void *pParam);
static void SensorFrameDoneISR(void *pData);
int CameraIspAlgo_Do3ASyncStats(IspProcFrameStatsInfo *ptFrameStatsInfo);
u64 CameraIspAlgo_AlignNextSensorFID(IspMidChData_t *pChData, u32 u32NextIqFrmCntDiff);
int CameraIspAlgo_IQProcFrame(u32 nCh, IspMidChData_t *pChData, MS_BOOL bCus3AProcFlag, u8 u8Sync3aMode);
void FrameDoneProcFrameMode(IspMidChData_t *pChData, u32 nParam);
static void FrameDoneProcRealTimeMode(IspMidChData_t *pChData, u32 nSerialCh);
void FrameDoneProc(void *pData, void *pParam);
void CameraIspCmdq_EnableTrigBus(void);
void FrameStartProc(void *pData, void *pParam);
void CameraIsp_UpdateFPS(IspMidChData_t *pChData);
int CameraContextSwitchIspPipeActive(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo);
int CameraContextSwitchIspPipeBypass(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo);
int CameraContextSwitch(u32 nSerialCh, u64 nMetaInfo);
static s32 CameraMemAlloc(u8 *pu8Name, u32 nSize, u64 *pPtr);
static s32 CameraMemFree(u64 u64MiuAddr);
static void *CameraMemMap(u64 u64MiuAddr, u32 u32Size, u8 bCache);
static void CameraMemUnmap(void *pVirtAddr);
static s32 CameraFlushCache(void *pVirtAddr, u32 u32Size);
int CameraAllocDmaBuffer(void *ptMemAlloc, char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pVirtAddr, u32 *pMiuAddr, u8 bCache);
int CameraFreeDmaBuffer(u32 nMiuAddr, u32 nVirt, u32 nBufSize);
int CameraIsp_WorkQueueInit(IspMidChData_t *pChData, u32 u32OpenCnt);
int CameraIsp_WorkQueueFlush(IspMidChData_t *pChData, u32 u32OpenCnt, MS_BOOL bReOpenFlag);
int CameraIsp_WorkQueueDeInit(IspMidChData_t *pChData, u32 u32OpenCnt);
int CameraIsp_Sync3AInit(u32 nCh, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_Sync3ADeinit(u32 nCh, IspMidChData_t *pChData);
int CameraIsp_HdrDivideModeInit(u32 nCh, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_HdrDivideModeDeinit(u32 nCh, IspMidChData_t *pChData);
int CameraIsp_InitChannelFmt(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_InitIspAttribute(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeAllocateBuffer(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeReleaseBuffer(u32 nPipe, IspMidChData_t *pChData);
int CameraIsp_HdrPipeInit(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeDeInit(u32 nPipe, IspMidChData_t *pChData);
static int CameraIsp_RawFetchConfig(CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int CameraRawFetch(u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int CameraRawFetchTrigger(u32 nSerialCh, CameraRawFetchNode_e eNode);
static int CameraIsp_RawStoreConfig(CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg);
void CameraISP_ImageStoreLineCntHitProc(void *pData, void *pParam);
int CameraRawStore(u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);
int CameraIspAlgo_LoadIQFile(u32 nCh, void **hnd);
void CameraIspAlgo_UnloadIQFile(u32 nSensorId, void **hnd);
int CameraCapture3AStatistic(u32 u32BufType, u32 u32VirAddr);
int CameraGetAeStats(int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int CameraGetAwbStats(int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY);
int CameraGetHistoStats(int nCh, int nHistoSel, unsigned int nBufSize, u16 *pHisto);
int CameraGetAfStats(int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num);
int CameraGetRgbIrHistoStats(int nCh, unsigned int nBufSize, u16 *pHisto);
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
int CameraSetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq);
int CameraGetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq);
int CameraGetAeInitStatus(int nCh, CusAeInitParam_t *pStatus);
int CameraGetAeCurStatus(int nCh, CusAEInfo_t *pStatus);
int CameraSetAeParam(int nCh, CusAEResult_t *pInput);
int CameraGetAwbCurStatus(int nCh, CusAWBInfo_t *pStatus);
int CameraSetAwbParam(int nCh, CusAwbOutput_t *pParam);
int CameraSetAeWinBlock(int nCh, u32 nBlkNumX, u32 nBlkNumY);
int CameraSetAeWinBlockRange(int nCh, RECT_t *pstRect);
int CameraSetAwbWinBlock(int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio);
int CameraSetAwbWinBlockRange(int nCh, RECT_t *pstRect);
int CameraGetAwbWinBlock(int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio);
int CameraSetHistoWins(int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraGetHistoWins(int nCh, MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraGetAfCurStatus(int nCh, CusAFInfo_t *pStatus);
int CameraSetAfParam(int nCh, CusAfResult_t *pInput);
int CameraIsp_EnableChannel3A(unsigned int nSerialCh, u32 nFlagCus3A);
int CameraIsp_EnableCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn);
int CameraIsp_GetStatusCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn);
int CameraIsp_SensorI2cRead(unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_SensorI2cWrite(unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_GetFrameMetaDataInfo(u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
int CameraIsp_SaveFrameMetaDataInfoToPool(IspMidChData_t *pChData);
int CameraIsp_SetNextFramePTS(CameraSetFramePts_t *ptSetFramePts);
int CameraIspEnableIrq(CameraIrqMode_e eMode, u32 u32Enable);
int CameraIspCheckIrq(CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus);
int CameraIsp_GetIrqNum(u32 *pIrqNum);
int CameraIsp_Suspend(void);
int CameraIsp_Resume(void);
int CameraCheckExtWdma420(void);
int CameraIspAssignMetadataBuffer(u32 nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer);
void CameraIsp_TriggerFrameEvent(u32 nSerialCh, u32 nType);
void CameraIsp_TriggerAlgoEvent(u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);
int CameraISP_ImageGetResolution(u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth);
int CameraISP_ImageStoreGetCounter(u32 u32Channel, u32 *pu32IspImageStoreCounter);
void CameraISP_ImageStoreDoneProc(void *pData, void *pParam);
MS_BOOL CameraIspCheckExtDmaRequestFromTool(u32 nCh, u32 *pAddr);
int CameraISP_ImageStoreEnable(u32 u32Channel, u32 u32Enable, u32 u32PhysicalAddr, u32 u32Width, u32 u32Height, u32 u32Node);
void CameraIsp_HdrPipeRdmaDoneProc(void *pData, void *pParam);
void CameraIsp_CaptureHdrRawRdmaDoneProc(void *pData, void *pParam);
void CameraIsp_CaptureHdrRawWdmaDoneProc(void *pData, void *pParam);
int CameraIsp_CaptureHdrPipeRawImage(u32 u32nChannel, u32 u32Enable, u32 u32PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth);
void CameraIsp_CaptureRawDmaDoneProc(void *pData, void *pParam);
int CameraIsp_CaptureRawImage(u32 u32nChannel, u32 u32Pipe, u32 u32PhysicalAddress);
static void CameraCmdqRegWM(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
static void CameraCmdqRegW(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
static unsigned int CameraCmdqRegWMaskMulti(struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
static int CameraCmdqPollWait(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int uMask, unsigned int u32TimeNs);
static void CameraCmdqCmdDelay(struct IspCmdqIf_t *pThis, unsigned int uTimeNs);
static void CameraCmdqBufModeRegWM(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
static void CameraCmdqBufModeRegW(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
static unsigned int CameraCmdqBufModeRegWMaskMulti(struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
int CameraIspAddCmdqWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdqIF, IspCmdqIrqEvent_e eIrqEvent);
void CameraIspChangeCmdqIfCallBack(IspCmdqIfCbMode_e eIspCmdqIfCbMode);
IspCmdqIf_t *CameraChangeIspRegCmdqIF(IspCmdqIf_t *pNew);
MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(MHAL_CMDQ_CmdqInterface_t *pNew, u8 bCmdQBufEn);
int CameraCmdqGetCmdqService(void);
void CameraCmdqReleaseCmdqService(void);
int CameraIspCmdqBuffer_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIspCmdqBuffer_DeInit(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_GetNextWrBufPtr(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_FinishBufferWrite(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_Process(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_CleanCmdq(void);
void CameraOS_MutexLock(void);
void CameraOS_MutexUnlock(void);
void IspMidEarlyInit(void);
void CameraFinalRelease(void);
int CameraDebugShowInfo(u32 nCh, char *sBuf, u32 nMaxLen);
void CameraDebugSetSensorFPS(int nCh, unsigned int nFps);
MLOAD_HANDLE CameraDebugGetMloadHandle(void);
void CameraDebugSetControlFlag(int nCh, u32 nItem, unsigned char bEn);
void CameraDebugAE(int nCh, int cmd, int val);
void CameraDebugAWB(int nCh, int cmd, int val);
void CameraDebugAF(int nCh, int cmd, int val);
void CameraDebugIQ(int nCh, int cmd, int val);
unsigned int CameraIsp_ChDataOpenedCounter(void);
unsigned int CameraIsp_GetVifChBySensorId(IspMidChData_t *pChData);
unsigned int CameraIsp_GetVifHdrChOffset(void);
unsigned int CameraIsp_VifCh2IspPipe(unsigned int nVifCh, IspMidChData_t *pChData);
int CameraIsp_CheckOpenAttrParamValid(CameraOpenAttr_t *pOpenAttr);
void CameraIspFPGA_LoadRegister(CameraOpenAttr_t *pOpenAttr);
int MhalCameraOpen(CameraOpenAttr_t *pOpenAttr);
void MhalCameraClose(u32 nSerialCh);
int CameraOpen(CameraMode_e eMode);
void CameraClose(void);
int CameraInit(void);
void CameraDeInit(void);

void DrvSclIfPortSizeConfig();
void ISP_RegWM();
int ms_get_temp(void);
int IQ_Debug_Check(iq_handle_t *handle, MS_U8 *ip_ind);
int IQ_Trigger_Froce(iq_handle_t *handle);
MS_S32 IQ_API20_Trigger_CHK(iq_handle_t *handle);
int IQ_Trigger_API(iq_handle_t *handle);
MS_S32 IQ_ISOIndexGet(iq_handle_t *handle);
MS_S32 IQ_ResolutionCheck(iq_handle_t *handle);
int IQ_ParamSetSwitch(iq_handle_t *handle, MS_U8 CHG_MOD, MS_U8 ip_ind);
void __stack_chk_fail();

IspMidHandle_t g_tIspMidHandler;
u16 g_Ispmid_globallock_Inited;

unsigned int g_nIspSkipFuncFlag;

IspAlgoInputHandle g_IspAlgoInput;

static u16 gu16CmdIspIdleFenceId;
static u16 gu16CmdIspDmaFenceId;

MS_S32 g_IspLoaclMhalCmdqAvailableID = -1;

int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize);

u32 IspGetRiuAddrBase(void);
u32 GetMiuSelBoundry(void);

void IspDriverThreadWqFlush(void);
int IspDriverThreadWqStatusNumWorks(void);

s32 DrvVif_SNRPad2DevID(u8 u8SNRPadID, u8 *u8DevID, u8 *u8PlaneID);
s32 DrvVif_Group2DevID(u8 u8GroupID, u8 *u8DevID);
s32 DrvVif_Dev2GroupID(u8 u8DevID, u8 *u8GroupID);
s32 DrvVif_Dev2ChnID(u8 u8DevID, u8 *u8ChnID);
u64 DrvVif_GetSensorFrmCnt64(u32 nVifChn);
u32 DrvVif_ChnID2DevID(u32 nChnID);
u32 DrvVif_GetDev2SNRPadID(u8 u8DevID, u8 *u8SNRPadID, u8 *u8PlaneID);

s32 DrvVif_GetVifChnByPipe(unsigned int u32VifPipe, unsigned int *u32VifChn);

int DrvVif_GetSensorInputFmt(VIF_CHANNEL_e ch);
int DrvVif_GetWdmaInputFmt(int wdma_id);

static ChipInfo_t g_ChipInfo;

static u32 g_Cus3ABypassMode;
static IspInOutAttr_t g_tIspAttrBackup;
static u32 gnHdrRingDivider = 8;
int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize);
static IspFrameMetaData_t tIspFrameMetaDataPool[16];
static IspFramePtsData_t tIspFramePtsData[16];
static unsigned int nIspFramePtsDataIndex;

void CameraIspSetCus3ABypass(int mode, int bypass)
{
    u32 u32Mode = mode;

    if (bypass)
        g_Cus3ABypassMode |= u32Mode;
    else
        g_Cus3ABypassMode &= ~u32Mode;

    ISPMID_DBG("[%s] mode = 0x%x, bypass = %d\n", __FUNCTION__, mode, bypass);
}

u32 CameraIspGetCus3ABypass(void)
{
    return g_Cus3ABypassMode;
}

void CameraIspSetHdrRingDivider(u32 nDiv)
{
    u32 uVar1;

    if (nDiv != 0)
    {
        gnHdrRingDivider = nDiv;
    }
    uVar1 = IspLogGetEn();
    if (uVar1 & 0x1)
    {
        CamOsPrintf("[%s] HDR Ring Divider = %d\n","CameraIspSetHdrRingDivider",gnHdrRingDivider);
        return;
    }
}

u32 CameraIspGetHdrRingDivider(void)
{
    return gnHdrRingDivider;
}

u64 CameraGetCurTime(CamOsTimeDiffUnit_e eUnit)
{
    CamOsTimespec_t tRes;

    CamOsGetMonotonicTime(&tRes);

    switch (eUnit)
    {
    case CAM_OS_TIME_DIFF_SEC:
        return (u64)tRes.nSec;
    case CAM_OS_TIME_DIFF_MS:
        return (u64)tRes.nSec * 1000 + tRes.nNanoSec / 1000000;
    case CAM_OS_TIME_DIFF_US:
        return (u64)tRes.nSec * 1000000 + tRes.nNanoSec / 1000;
    case CAM_OS_TIME_DIFF_NS:
        return (u64)tRes.nSec * 1000000000 + tRes.nNanoSec;
    default:
        return 0;
    }
}

u8 CameraIsp_MaskVifInput(CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u8 u8PreMaskEn;

    if (!hIsp)
        return 0;

    if (IspMid_IsFrameMode(eRunningMode))
        return 0;

    u8PreMaskEn = DrvIsp_Vif_InputMask(hIsp, nPipe, u8MaskEn);
    if (IspMid_IsEnableHdrPipe(eRunningMode))
        DrvIsp_Vif_InputMask(hIsp, nPipe + 1, u8MaskEn);

    return u8PreMaskEn;
}

u8 CameraIsp_MaskIspInput(CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u8 u8PreMaskEn;

    if (!hIsp)
        return 0;

    u8PreMaskEn = DrvIsp_SetIspInputMask(hIsp, nPipe, u8MaskEn);
    if (!IspMid_IsFrameMode(eRunningMode) && IspMid_IsEnableHdrPipe(eRunningMode))
        DrvIsp_SetIspInputMask(hIsp, nPipe + 1, u8MaskEn);

    return u8PreMaskEn;
}

u32 CameraIsp_EnableIspRegShadow(CameraMode_e eRunningMode, u32 nPipe, u8 u8En)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!hIsp)
        return -1;

    DrvIspEnableHwRegShadow(hIsp, nPipe, u8En);
    if (IspMid_IsEnableHdrPipe(eRunningMode))
        DrvIspEnableHwRegShadow(hIsp, nPipe + 1, u8En);

    return 0;
}

void IspMidRegWM(MHAL_CMDQ_CmdqInterface_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uVal, u16 Mask)
{
    int ret;

    if (pCmqInterface_t)
    {
        ret = pCmqInterface_t->MHAL_CMDQ_WriteRegCmdqMask(pCmqInterface_t, (uBank << 8) + (uOffset << 1), uVal, Mask);
        if (ret)
            ISPMID_ERR("cmdq fail!!!!!!!!!!!!\n");
    }
    else if (IspGetRiuAddrBase())
    {
        u32 *regAddr = (u32 *)(IspGetRiuAddrBase() + (((uBank << 8) + (uOffset << 1)) << 1));
        u16 regVal = *(volatile u16 *)regAddr;

        regVal = (regVal & ~Mask) | (uVal & Mask);
        *(volatile u32 *)regAddr = regVal;
    }
}

u16 IspReadRegWithBankAddr(u32 u32BankAddr)
{
    u32 ulCurAddr = IspGetRiuAddrBase() + ((u32BankAddr & 0xFFFFFF) << 1);
    u16 u16Value = *(volatile u16 *)ulCurAddr;

    return u16Value;
}

static MS_BOOL CameraIsp_CheckChipCapability(CameraOpenAttr_t *pAttr)
{
    return DrvIsp_CheckChipCapability(pAttr->nCropWidth, pAttr->nCropHeight);
}

static u16 _IspMid_GetVpeCmdqFenceId(void)
{
    return DrvIsp_GetVpeCmdqFenceId();
}

int CameraIsp_RegisterCallbackAPI(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pChData || !hIsp)
    {
        ISPMID_DBG("%s channel not exist\n", __FUNCTION__);
        return -1;
    }

    if (DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_FRAME_START, FrameStartProc, &g_tIspMidHandler))
        return -1;

    if (DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_FRAME_DONE, FrameDoneProc, &g_tIspMidHandler))
        return -1;

    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA0_HIT_LINE_CNT, SensorFrameDoneISR, (void *)0);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA1_HIT_LINE_CNT, SensorFrameDoneISR, (void *)1);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA2_HIT_LINE_CNT, SensorFrameDoneISR, (void *)2);

    return 0;
}

int CameraIsp_UnRegisterCallbackAPI(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    int iVar2;

    handle = DrvIsp_GetHandle();
    if ((pChData == NULL) || (handle == (ISP_DRV_HANDLE)0x0))
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x1)
        {
            CamOsPrintf("%s channel not exist\n","CameraIsp_UnRegisterCallbackAPI");
        }
        iVar2 = -1;
    }
    else
    {
        DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_FRAME_START,(DrvIspCallback)0x0,NULL);
        DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_FRAME_DONE,(DrvIspCallback)0x0,NULL);
        DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT,(DrvIspCallback)0x0,NULL);
        if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0] != (ISRCB_Handle)0x0)
        {
            ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0]);
        }
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0] = (ISRCB_Handle)0x0;
        if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1] != (ISRCB_Handle)0x0)
        {
            ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1]);
        }
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1] = (ISRCB_Handle)0x0;
        if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2] != (ISRCB_Handle)0x0)
        {
            ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2]);
        }
        iVar2 = 0;
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2] = (ISRCB_Handle)0x0;
    }
    return iVar2;
}

u8 IspMid_IsFrameMode(CameraMode_e eMode)
{
    u8 nRet = 0;

    if ((eMode == eFrameModeNoHDR) || (eMode == eFrameModeHDR) || (eMode == eFrameModeYUV))
        nRet = 1;

    return nRet;
}

u8 IspMid_IsEnableHdrPipe(CameraMode_e eMode)
{
    u8 nRet = 0;

    if ((eMode == eRealTimeModeHDR) || (eMode == eFrameModeHDR))
        nRet = 1;

    return nRet;
}

u8 IspMid_IsHdrType(CameraHDRType_e eHdrType)
{
    u8 nRet = 0;

    if ((eHdrType == eCameraHDRType_VC) || (eHdrType == eCameraHDRType_DOL) || (eHdrType == eCameraHDRType_EMB) || (eHdrType == eCameraHDRType_LI))
        nRet = 1;

    return nRet;
}

u8 IspMid_IsRGBIRType(SEN_RGBIR eRGBIRID)
{
    u8 nRet = 0;

    if (eRGBIRID < RGBIR_NONE)
        nRet = 1;

    return nRet;
}

u8 IspMid_IsPost3DNR(CameraMode_e eMode, CameraHDRType_e eHdrType)
{
    u8 nRet = 0;

    if (DrvIsp_IsHwPost3DNR())
        nRet = 1;
    else if (IspMid_IsEnableHdrPipe(eMode))
        nRet = 1;
    else if (IspMid_IsHdrType(eHdrType))
        nRet = 1;

    return nRet;
}

u8 IspMid_IsYUV(CameraPixelFormat_e ePixelFmt, IspMidChData_t *pChData)
{
    u8 nRet = 0;

    if ((ePixelFmt == eCameraPixelFormat_YUYV) || (ePixelFmt == eCameraPixelFormat_NV12))
        nRet = 1;
    else if (pChData && pChData->tIspAttr.bIsDomainYUV)
        nRet = 1;

    return nRet;
}

u8 IspMid_IsGamma16to12Enable(CameraMode_e eMode, CameraHDRType_e eHdrType, CameraPixelFormat_e ePixelFmt)
{
    u8 nRet = 0;

    if (IspMid_IsEnableHdrPipe(eMode) || IspMid_IsHdrType(eHdrType) || (ePixelFmt == eCameraPixelFormat_Bayer16BPP))
        nRet = 1;

    return nRet;
}

u8 IspMid_IsSensorBindExist(u32 nSensorID)
{
    return nSensorID < 4;
}


u8 IspMid_IsSync3AMode(IspMidChData_t *pChData)
{
    u8 uVar1;

    uVar1 = 0;
    if ((pChData != NULL) && (uVar1 = 0, pChData->eChGroupID != E_CAMERA_GROUP_NONE))
    {
        uVar1 = 1;
    }
    return uVar1;
}

u8 IspMid_GetSync3AChannel(u32 nMasterSyncCh, IspMidChData_t *pMasterSyncChData, u32 *pTotalSlaveChNum, u32 *pSlaveSyncCh)
{
    IspMidChData_t *pChData;
    u32 nCount = 0;
    u32 n;
    u8 bRet = 0;

    if (IspMid_IsSync3AMode(pMasterSyncChData))
    {
        for (n = 0; n < 4; n++)
        {
            pChData = g_tIspMidHandler.pChData[n];
            if (pChData && pChData->bChEnabled && n != nMasterSyncCh && pChData->eChGroupID == pMasterSyncChData->eChGroupID)
                pSlaveSyncCh[nCount++] = n;
        }
        bRet = 1;
    }
    *pTotalSlaveChNum = nCount;

    return bRet;
}

u8 IspMid_IsHdrDivideMode(IspMidChData_t *pChData)
{
    u8 uVar1;

    uVar1 = 0;
    if ((pChData != NULL) && (uVar1 = 0, pChData->bHdrDivModeEn != 0))
    {
        uVar1 = 1;
    }
    return uVar1;
}

u8 IspMid_IsHdrLefFrame(IspMidChData_t *pChData)
{
    u8 uVar1;
    bool bVar2;

    uVar1 = IspMid_IsHdrDivideMode(pChData);
    bVar2 = false;
    if (uVar1 != 0)
    {
        bVar2 = *(int *)((int)pChData + 0x186a8) == 2;
    }
    return bVar2;
}

static void CameraSwitchToNextIqIndex(IspMidChData_t *pChData)
{
    if (!pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch data:%p\n", __FUNCTION__, pChData);
    }

    pChData->ntIq_active_index = (pChData->ntIq_active_index + 1) % 3;
}

static void CameraSwitchToNextIqPerFrameIndex(IspMidChData_t *pChData)
{
    if (!pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch data:%p\n", __FUNCTION__, pChData);
    }

    pChData->ntIqPerFrame_active_index = (pChData->ntIqPerFrame_active_index + 1) % 9;
}

static void _IspIqApplyShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, MS_BOOL bLoadAll, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    u32 uVar1;
    ISP_SHAD_ENUM BlkInd;
    u8 *puVar2;

    uVar1 = IspLogGetEn();
    if (uVar1 & 0x10)
    {
        CamOsPrintf("IspShadow apply\n");
    }
    if (eIqGroup < eCameraIqGroup1_FS)
    {
        BlkInd = SHAD_DECOMP;
        puVar2 = pIspShd->dirty;
        do
        {
            if ((bLoadAll != 0) || (*puVar2 != 0))
            {
                if (BlkInd == SHAD_WDRTBL)
                {
                    if (eIqGroup != eCameraIqGroup0_FS)
                    {
LAB_0003ba5c:
                        DrvIsp_ApplyShadow(handle,&pIspShd->Shd,pShdPerFrame,BlkInd);
                        *puVar2 = 0;
                        uVar1 = IspLogGetEn();
                        if (uVar1 & 0x10)
                        {
                            CamOsPrintf("IspReg apply ID=%d\n",BlkInd);
                        }
                    }
                }
                else if (eIqGroup != eCameraIqGroup0_FE) goto LAB_0003ba5c;
            }
            BlkInd = BlkInd + SHAD_NR3D;
            puVar2 = puVar2 + 1;
        } while (BlkInd != SHAD_ISP_BLKMAX);
    }
}

static void _CameraIsp_ApplyIQ(IspMidHandle_t *pIspMidHandler, u32 nChIndex, CameraIqGroup_e eIqGroup, u32 utIq_index, u32 utIqPerFrame_index)
{
    IspMidChData_t *pChData = pIspMidHandler->pChData[nChIndex];
    IqInfo_t *pIq = &pChData->tIq[utIq_index];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    MloadCmdqIf_t *pCmdqIF;
    void *pTempWdrBuf;
    u8 nLoadAllMode;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error! nCh %d\n", __FUNCTION__, 914, nChIndex);
        return;
    }

    if (!hIsp)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 921);
        return;
    }

    nLoadAllMode = (IspMid_IsFrameMode(pChData->eRunningMode) == 1) ? 1 : 0;

    switch (eIqGroup)
    {
        case eCameraIqGroup0_FS:
            pChData->nApplyIQFsResult = 0;
            pChData->u32ApplyIQFsCnt++;

            if ((pChData->nCtrlFlag & 0x1) && (pChData->IqNE0.dummy2 != 0xDB))
                _IspIqApplyShadow(hIsp, &pIq->tIqOutput.tIsp, eIqGroup, nLoadAllMode, &pChData->tIqShdPerFrame[utIqPerFrame_index]);

            if ((pChData->nCtrlFlag & 0x4) && (pChData->IqNE0.dummy2 != 0xDB))
            {
                pTempWdrBuf = IspMLoadConvertBuffAddr(I6E_MLOAD_ID_WDR_LPF_BUF, &pIq->tIqOutput.tMload);
                if (pTempWdrBuf)
                    memcpy(pTempWdrBuf, (void *)pChData->tIspWdrBuf.nVirt, IspMLoadGetWdrSize());
                pIspMidHandler->tMemAlloc.flush_cache((void *)pChData->tIspWdrBuf.nVirt, IspMLoadGetWdrSize());

                pCmdqIF = (MloadCmdqIf_t *)&pIspMidHandler->tIspCmdQ;
                if (!pIspMidHandler->tIspCmdQ.RegWM)
                    pCmdqIF = NULL;

                pChData->nMloadFireResult = IspMloadCombieSet(pChData->hMload, &pIq->tIqOutput.tMload, pCmdqIF,
                                                              nLoadAllMode ? (MLOAD_ID_ACT_FORCE | MLOAD_ID_ACT_FRAME_ACTIVE) : MLOAD_ID_ACT_FRAME_ACTIVE);
                if (pChData->nMloadFireResult == 0)
                    pChData->u32MloadProcCnt++;
                else if (nLoadAllMode)
                    pChData->u32MloadLostCnt++;
            }
            break;
        case eCameraIqGroup0_FE:
            pChData->nApplyIQFeResult = 0;
            pChData->u32ApplyIQFeCnt++;

            if ((pChData->nCtrlFlag & 0x1) && (pChData->IqNE0.dummy2 != 0xDB))
                _IspIqApplyShadow(hIsp, &pIq->tIqOutput.tIsp, eIqGroup, nLoadAllMode, &pChData->tIqShdPerFrame[utIqPerFrame_index]);
            break;
        default:
            break;
    }
}

void Camera3DNR_GetConfigByLevel(u32 n3DnrLevel, u32 *pnDnrEngineToEnableNum, Isp3DNRCompressLevel_e *ptDnrEngineBitDepth)
{
    if (n3DnrLevel == 1)
    {
        *pnDnrEngineToEnableNum = 1;
        *ptDnrEngineBitDepth = eIsp3DNRCompressLevel_2;
    }
    else
    {
        if (n3DnrLevel == 2)
        {
            *pnDnrEngineToEnableNum = 1;
        }
        else
        {
            *pnDnrEngineToEnableNum = 0;
        }
        *ptDnrEngineBitDepth = eIsp3DNRCompressLevel_0;
    }
    ptDnrEngineBitDepth[1] = eIsp3DNRCompressLevel_0;
    if (1 < *pnDnrEngineToEnableNum)
    {
        *pnDnrEngineToEnableNum = 1;
    }
}

static void Camera3DNR_SoftwareResetFor1stFrame(u32 u323dnr_level)
{
    ISP_DRV_HANDLE handle;
    u32 local_24;
    Isp3DNRCompressLevel_e tDnrBitDepth[2];

    handle = DrvIsp_GetHandle();
    local_24 = 1;
    tDnrBitDepth[0] = eIsp3DNRCompressLevel_0;
    tDnrBitDepth[1] = eIsp3DNRCompressLevel_0;
    Camera3DNR_GetConfigByLevel(u323dnr_level,&local_24,tDnrBitDepth);
    DrvIsp_DNREngineSoftwareResetFor1stFrame(handle,0,local_24 != 0);
}

void Camera3DNR_Enable(u32 n3DnrLevel)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u32 u32DnrEngineToEnableNum = 0;
    Isp3DNRCompressLevel_e tDnrBitDepth[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};
    u32 i;

    Camera3DNR_GetConfigByLevel(n3DnrLevel, &u32DnrEngineToEnableNum, tDnrBitDepth);

    for (i = 0; i < 1; i++)
    {
        DrvIsp_DNREngineClockEnable(hIsp, i, 1);
        DrvIsp_DNREngineEnable(hIsp, i, (i < u32DnrEngineToEnableNum) ? 1 : 0);
    }
}

u8 Camera3DNR_BlockWidth(u8 u8DramID, IspDNRDramRowMode_e RowMode, Isp3DNRCompressLevel_e BitDepth, u32 width)
{
    u8 u8BankNum;
    u32 u32Miu_rd_cnt;
    u32 u32Bank_Offset;
    u16 u16BlockWidth[2] = {128, 256};
    u8 i;

    if ((u8DramID == 2) || (u8DramID == 3))
        u8BankNum = 8;
    else
        u8BankNum = 4;

    if (BitDepth == eIsp3DNRCompressLevel_2)
        u32Bank_Offset = ((width + 15) / 16) * 16;
    else
        u32Bank_Offset = ((width + 9) / 10) * 16;

    for (i = 0; i < 2; i++)
    {
        u32Miu_rd_cnt = (u32Bank_Offset + u16BlockWidth[i] - 1) / u16BlockWidth[i];
        if (u32Miu_rd_cnt % u8BankNum)
            return i;
    }

    return eIspDNRBlock_128;
}

int Camera3DNR_AllocateBuffer(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, CameraMemAlloctor_t *ptMemAlloc, u32 n3DnrLevel)
{
    u8 uVar1;
    u8 uVar2;
    u8 bVar3;
    MS_BOOL MVar4;
    u32 uVar5;
    u32 uVar6;
    char *pcVar7;
    int iVar8;
    u16 uVar9;
    SEN_BAYER SVar10;
    u32 nReqSize;
    u32 *puVar11;
    u16 uVar12;
    u32 uVar13;
    u8 *puVar14;
    FrameBufferInfo_t *pFVar15;
    int iVar16;
    u32 local_4c;
    u32 local_40;
    u32 local_3c;
    void *local_38;
    u32 local_34;
    Isp3DNRCompressLevel_e tDnrBitDepth[2];

    local_40 = 0;
    tDnrBitDepth[0] = eIsp3DNRCompressLevel_0;
    tDnrBitDepth[1] = eIsp3DNRCompressLevel_0;
    local_3c = 0;
    local_38 = NULL;
    local_34 = 0;
    if ((ptDnrAttr == NULL) || (ptIspAttr == NULL))
    {
LAB_0003db2a:
        iVar16 = -1;
    }
    else
    {
        Camera3DNR_GetConfigByLevel(n3DnrLevel,&local_40,tDnrBitDepth);
        uVar1 = DrvIsp_ReadDramId();
        uVar2 = IspMid_IsPost3DNR(ptIspAttr->eMode,ptIspAttr->eHdrType);
        if (uVar2 == 0)
        {
            uVar12 = ptIspAttr->u16InWidth;
            uVar9 = ptIspAttr->u16InHeight;
        }
        else
        {
            uVar9 = (u16)(ptIspAttr->tCrop).h;
            uVar12 = (u16)(ptIspAttr->tCrop).w;
        }
        ptDnrAttr->u16InWidth = uVar12;
        ptDnrAttr->u16InHeight = uVar9;
        SVar10 = ptIspAttr->eSnrBayerID;
        ptDnrAttr->eRowMode = eIspDNRDramRow_2K;
        ptDnrAttr->eBayerId = SVar10;
        ptDnrAttr->eBitDepth = tDnrBitDepth[0];
        bVar3 = Camera3DNR_BlockWidth(uVar1,eIspDNRDramRow_2K,tDnrBitDepth[0],(u32)uVar12);
        ptDnrAttr->eBlockWidth = (u32)bVar3;
        ptDnrAttr->ePreHistDS = E_ISP_DNR_PREHIST_DS_1_8;
        if (uVar1 == 0)
        {
            uVar13 = 0x20202020;
        }
        else
        {
            uVar13 = 0x40404040;
        }
        ptDnrAttr->u8RefRdmaReqThrd = (s8)uVar13;
        ptDnrAttr->u8RefRdmaReqMax = (s8)((u32)uVar13 >> 8);
        ptDnrAttr->u8RefWdmaReqThrd = (s8)((u32)uVar13 >> 0x10);
        ptDnrAttr->u8RefWdmaReqMax = (s8)((u32)uVar13 >> 0x18);
        MVar4 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType);
        if (MVar4 == 0)
        {
            ptDnrAttr->bRingMode = 0;
            ptDnrAttr->eDataMode = eIspDNRLinearMode;
        }
        else
        {
            ptDnrAttr->eDataMode = eIspDNRBlockMode;
            uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
            if (uVar1 == 1)
            {
                ptDnrAttr->bRingMode = 0;
            }
            else
            {
                ptDnrAttr->bRingMode = 1;
            }
        }
        pFVar15 = pChData->t3dnr_hist_buf;
        puVar14 = &pChData->bChEnabled;
        for (local_4c = 0; local_4c < local_40; local_4c = local_4c + 1)
        {
            pFVar15->nWidth = (u32)ptDnrAttr->u16InWidth;
            pFVar15->nHeight = (u32)ptDnrAttr->u16InHeight;
            pFVar15->nPitch = (u32)ptDnrAttr->u16InWidth;
            uVar5 = DrvIsp_3DNR_CalHistBufSize(ptDnrAttr);
            iVar16 = CameraAllocDmaBuffer (ptMemAlloc,"DNR_INFO1",uVar5,&local_3c,(u32 *)&local_38,&local_34,0);
            if (iVar16 == -1)
            {
                uVar6 = IspLogGetEn();
                if (uVar6 & 0x2)
                {
                    pcVar7 = "[%s] Fail to allocate HIST buffer!!!!!\n";
LAB_0003dc22:
                    CamOsPrintf(pcVar7,"Camera3DNR_AllocateBuffer");
                    return -1;
                }
                goto LAB_0003db2a;
            }
            pFVar15->nPhysAddr = local_3c;
            pFVar15->nVirt = (u32)local_38;
            pFVar15->nMiuAddr = local_34;
            pFVar15->nBufSize = uVar5;
            if (*puVar14 != 0)
            {
                memset(local_38,0,uVar5);
            }
            ptDnrAttr->u32HistBaseAddr = local_34;
            pFVar15[1].nWidth = (u32)ptDnrAttr->u16InWidth;
            pFVar15[1].nHeight = (u32)ptDnrAttr->u16InHeight;
            pFVar15[1].nPitch = (u32)ptDnrAttr->u16InWidth;
            if (ptDnrAttr->eDataMode == eIspDNRLinearMode)
            {
                iVar16 = 1;
            }
            else
            {
                iVar16 = 2;
            }
            uVar5 = DrvIsp_3DNR_CalRefBufSize(ptDnrAttr);
            if (uVar5 == 0) goto LAB_0003db2a;
            nReqSize = uVar5 * iVar16;
            iVar8 = CameraAllocDmaBuffer (ptMemAlloc,"DNR_INFO0",nReqSize,&local_3c,(u32 *)&local_38,&local_34,0);
            if (iVar8 == -1)
            {
                uVar6 = IspLogGetEn();
                if (uVar6 & 0x2)
                {
                    pcVar7 = "[%s] Fail to allocate REF buffer!!!!!\n";
                    goto LAB_0003dc22;
                }
                goto LAB_0003db2a;
            }
            pFVar15[1].nPhysAddr = local_3c;
            pFVar15[1].nVirt = (u32)local_38;
            pFVar15[1].nMiuAddr = local_34;
            pFVar15[1].nBufSize = nReqSize;
            if (*puVar14 != 0)
            {
                memset(local_38,0,nReqSize);
            }
            if (ptDnrAttr->eDataMode == eIspDNRLinearMode)
            {
                ptDnrAttr->u32RefBaseRdmaAddr[0] = local_34;
                ptDnrAttr->u32RefBaseWdmaAddr[0] = local_34;
            }
            else
            {
                uVar5 = uVar5 + local_34;
                if (ptDnrAttr->bRingMode == 0)
                {
                    ptDnrAttr->u32RefBaseWdmaAddr[0] = local_34;
                    ptDnrAttr->u32RefBaseRdmaAddr[0] = uVar5;
                }
                else
                {
                    ptDnrAttr->u32RefBaseRdmaAddr[0] = local_34;
                    ptDnrAttr->u32RefBaseWdmaAddr[0] = local_34;
                    ptDnrAttr->u32RefBaseRdmaAddr[1] = uVar5;
                    ptDnrAttr->u32RefBaseWdmaAddr[1] = uVar5;
                    if (iVar16 == 2)
                    {
                        ptDnrAttr->u32RefBaseRdmaAddr[2] = local_34;
                        ptDnrAttr->u32RefBaseWdmaAddr[2] = local_34;
                        ptDnrAttr->u32RefBaseRdmaAddr[3] = uVar5;
                        ptDnrAttr->u32RefBaseWdmaAddr[3] = uVar5;
                    }
                }
            }
            MVar4 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType);
            if (MVar4 != 0)
            {
                pFVar15[2].nWidth = (u32)ptDnrAttr->u16InWidth;
                pFVar15[2].nHeight = (u32)ptDnrAttr->u16InHeight;
                pFVar15[2].nPitch = (u32)ptDnrAttr->u16InWidth;
                uVar5 = DrvIsp_MotionCalBufSize((u32)ptDnrAttr->u16InWidth,(u32)ptDnrAttr->u16InHeight);
                iVar16 = CameraAllocDmaBuffer (ptMemAlloc,"DNR_INFO2",uVar5 << 1,&local_3c,(u32 *)&local_38,&local_34, 0);
                if (iVar16 == -1)
                {
                    uVar6 = IspLogGetEn();
                    if (uVar6 & 0x2)
                    {
                        pcVar7 = "[%s] Fail to allocate MOT buffer!!!!!\n";
                        goto LAB_0003dc22;
                    }
                    goto LAB_0003db2a;
                }
                pFVar15[2].nPhysAddr = local_3c;
                pFVar15[2].nVirt = (u32)local_38;
                pFVar15[2].nMiuAddr = local_34;
                pFVar15[2].nBufSize = uVar5 << 1;
                if (*puVar14 != 0)
                {
                    memset(local_38,0,uVar5);
                }
                MVar4 = ptDnrAttr->bRingMode;
                puVar11 = (pChData->stMotionAttr).u32MotBaseRdmaAddr;
                uVar5 = local_34 + uVar5;
                (pChData->stMotionAttr).u32MotBaseWdmaAddr[0] = local_34;
                if (MVar4 == 0)
                {
                    *puVar11 = uVar5;
                }
                else
                {
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[1] = uVar5;
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[2] = local_34;
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[3] = uVar5;
                    *puVar11 = local_34;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[1] = uVar5;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[2] = local_34;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[3] = uVar5;
                }
                uVar6 = IspLogGetEn();
                if (uVar6 & 0x8)
                {
                    CamOsPrintf("Motion PhyL:0x%x, Virt:0x%x, MIU:0x%x\n",local_3c,local_38,local_34);
                }
            }
            MVar4 = DrvIsp_NE_IsSupported();
            if ((MVar4 != 0) && (MVar4 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType), MVar4 == 0))
            {
                pFVar15[2].nWidth = (u32)ptDnrAttr->u16InWidth;
                pFVar15[2].nHeight = (u32)ptDnrAttr->u16InHeight;
                pFVar15[2].nPitch = (u32)ptDnrAttr->u16InWidth;
                uVar5 = DrvIsp_NE_CalBufSize((u32)ptDnrAttr->u16InWidth,(u32)ptDnrAttr->u16InHeight);
                iVar16 = CameraAllocDmaBuffer (ptMemAlloc,"DNR_INFO3",uVar5 << 1,&local_3c,(u32 *)&local_38,&local_34, 0);
                if (iVar16 == -1)
                {
                    uVar6 = IspLogGetEn();
                    if (uVar6 & 0x2)
                    {
                        pcVar7 = "[%s] Fail to allocate NE buffer!!!!!\n";
                        goto LAB_0003dc22;
                    }
                    goto LAB_0003db2a;
                }
                pFVar15[2].nPhysAddr = local_3c;
                pFVar15[2].nVirt = (u32)local_38;
                pFVar15[2].nMiuAddr = local_34;
                pFVar15[2].nBufSize = uVar5 << 1;
                if (*puVar14 != 0)
                {
                    memset(local_38,0,uVar5);
                }
                MVar4 = ptDnrAttr->bRingMode;
                puVar11 = (pChData->stMotionAttr).u32MotBaseRdmaAddr;
                uVar5 = uVar5 + local_34;
                (pChData->stMotionAttr).u32MotBaseWdmaAddr[0] = local_34;
                if (MVar4 == 0)
                {
                    *puVar11 = uVar5;
                }
                else
                {
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[1] = uVar5;
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[2] = local_34;
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[3] = uVar5;
                    *puVar11 = local_34;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[1] = uVar5;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[2] = local_34;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[3] = uVar5;
                }
                uVar6 = IspLogGetEn();
                if (uVar6 & 0x8)
                {
                    CamOsPrintf("NE PhyL:0x%x, Virt:0x%x, MIU:0x%x\n",local_3c,local_38,local_34);
                }
            }
            pFVar15 = pFVar15 + 1;
        }
        iVar16 = 0;
    }
    return iVar16;
}

int Camera3DNR_ReleaseBuffer(IspMidChData_t *pChData)
{
    u32 uVar1;

    uVar1 = pChData->t3dnr_hist_buf[0].nMiuAddr;
    if (uVar1 != 0)
    {
        CameraFreeDmaBuffer(uVar1,pChData->t3dnr_hist_buf[0].nVirt,pChData->t3dnr_hist_buf[0].nBufSize);
        memset(pChData->t3dnr_hist_buf,0,0x1c);
    }
    uVar1 = pChData->t3dnr_ref_buf[0].nMiuAddr;
    if (uVar1 != 0)
    {
        CameraFreeDmaBuffer(uVar1,pChData->t3dnr_ref_buf[0].nVirt,pChData->t3dnr_ref_buf[0].nBufSize);
        memset(pChData->t3dnr_ref_buf,0,0x1c);
    }
    uVar1 = pChData->t3dnr_motion_buf[0].nMiuAddr;
    if (uVar1 != 0)
    {
        CameraFreeDmaBuffer(uVar1,pChData->t3dnr_motion_buf[0].nVirt, pChData->t3dnr_motion_buf[0].nBufSize);
        memset(pChData->t3dnr_motion_buf,0,0x1c);
    }
    return 0;
}

void Camera3DNR_Init(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, u32 n3DnrLevel)
{
    u32 *puVar1;
    MS_BOOL MVar8;
    u8 uVar9;
    ISP_DRV_HANDLE handle;
    u32 uVar10;
    u32 uVar11;
    u32 uVar12;
    u32 *puVar14;
    int iVar15;
    int iVar16;
    u32 *puVar19;
    u32 dnr_engine;
    int iVar22;
    u32 uVar23;
    FrameBufferInfo_t *pFVar24;
    u32 local_94;
    Isp3DNRCompressLevel_e tDnrBitDepth[2];
    IspROTAttr_t stRotAttr;
    IspMotionAttr_t stMottionAttr;

    handle = DrvIsp_GetHandle();
    local_94 = 0;
    tDnrBitDepth[0] = eIsp3DNRCompressLevel_0;
    tDnrBitDepth[1] = eIsp3DNRCompressLevel_0;
    memset(&stRotAttr,0,0x2c);
    memset(&stMottionAttr,0,0x34);
    Camera3DNR_GetConfigByLevel(n3DnrLevel,&local_94,tDnrBitDepth);
    if ((ptDnrAttr->eBitDepth == tDnrBitDepth[0]) && ((MVar8 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType), MVar8 == 0 || (ptDnrAttr->eDataMode == eIspDNRBlockMode))))
    {
        uVar9 = IspMid_IsPost3DNR(ptIspAttr->eMode,ptIspAttr->eHdrType);
        if (uVar9 == 0)
        {
            uVar10 = (u32)ptIspAttr->u16InWidth;
            uVar23 = (u32)ptIspAttr->u16InHeight;
        }
        else
        {
            uVar23 = (ptIspAttr->tCrop).h;
            uVar10 = (ptIspAttr->tCrop).w;
        }
        pFVar24 = pChData->t3dnr_hist_buf;
        for (dnr_engine = 0; dnr_engine < local_94; dnr_engine = dnr_engine + 1)
        {
            if (((((pFVar24->nPhysAddr == 0) || (pFVar24[1].nPhysAddr == 0)) || (pFVar24->nWidth < uVar10) ) || ((pFVar24->nHeight < uVar23 || (pFVar24[1].nWidth < uVar10)))) || (pFVar24[1].nHeight < uVar23))
            {
                uVar11 = IspLogGetEn();
                if (uVar11 & 0x2)
                {
                    CamOsPrintf("%s, line:%d error!\n","Camera3DNR_Init",0x5b8);
                }
            }
            else
            {
                DrvIsp_DNREngineInit(handle,dnr_engine,ptDnrAttr);
            }
            pFVar24 = pFVar24 + 1;
        }
        stRotAttr.u8MiuReqNum = DrvIsp_ROT_GetMiuReqNum();
        stRotAttr.eRotType = ptIspAttr->eIspRotType;
        stRotAttr.eDataMode = ptDnrAttr->eDataMode;
        stRotAttr.u16InWidth = ptDnrAttr->u16InWidth;
        stRotAttr.u16InHeight = ptDnrAttr->u16InHeight;
        stRotAttr.eBitDepth = (u32)(ptDnrAttr->eBitDepth == eIsp3DNRCompressLevel_0);
        stRotAttr.eRowMode = ptDnrAttr->eRowMode;
        stRotAttr.eBlockWidth = ptDnrAttr->eBlockWidth;
        stRotAttr.u8MiuReqCycle = '@';
        stRotAttr.bRingMode = ptDnrAttr->bRingMode;
        if (ptDnrAttr->eDataMode == eIspDNRBlockMode)
        {
            if (ptDnrAttr->bRingMode == 0)
            {
                stRotAttr.u32BaseAddr[0] = ptDnrAttr->u32RefBaseRdmaAddr[0];
            }
            else
            {
                uVar9 = IspMid_IsPost3DNR(ptIspAttr->eMode,ptIspAttr->eHdrType);
                iVar22 = 0;
                puVar14 = stRotAttr.u32BaseAddr;
                if (uVar9 == 0)
                {
                    iVar15 = 0;
                }
                else
                {
                    iVar15 = 3;
                }
                do
                {
                    iVar16 = iVar15 + 1;
                    iVar22 = iVar22 + 1;
                    if (iVar16 == 4)
                    {
                        iVar16 = 0;
                    }
                    *puVar14 = ptDnrAttr->u32RefBaseWdmaAddr[iVar15];
                    puVar14 = puVar14 + 1;
                    iVar15 = iVar16;
                } while (iVar22 != 4);
            }
        }
        pChData->stRotAttr = stRotAttr;
        DrvIsp_ROTEngineInit(handle,&stRotAttr);
        MVar8 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType);
        stMottionAttr.bRingMode = ptDnrAttr->bRingMode;
        if ((MVar8 != 0) && (stMottionAttr.bRingMode == 0))
        {
            uVar12 = ptDnrAttr->u32RefBaseRdmaAddr[0];
            ptDnrAttr->u32RefBaseRdmaAddr[0] = ptDnrAttr->u32RefBaseWdmaAddr[0];
            ptDnrAttr->u32RefBaseWdmaAddr[0] = uVar12;
        }
        stMottionAttr.bDnrEnable = local_94 != 0;
        stMottionAttr.eRotType = ptIspAttr->eIspRotType;
        stMottionAttr.u16InWidth = ptDnrAttr->u16InWidth;
        stMottionAttr.u16InHeight = ptDnrAttr->u16InHeight;
        stMottionAttr.u8WdmaMiuReqNum = ' ';
        stMottionAttr.u8WdmaMiuReqCycle = '@';
        stMottionAttr.u8RdmaMiuReqNum = ' ';
        stMottionAttr.u8RdmaMiuReqCycle = '@';
        if (stMottionAttr.bRingMode == 0)
        {
            stMottionAttr.u32MotBaseRdmaAddr[0] = (pChData->stMotionAttr).u32MotBaseRdmaAddr[0];
            stMottionAttr.u32MotBaseWdmaAddr[0] = (pChData->stMotionAttr).u32MotBaseWdmaAddr[0];
        }
        else
        {
            puVar19 = (pChData->stMotionAttr).u32MotBaseRdmaAddr;
            puVar14 = stMottionAttr.u32MotBaseRdmaAddr;
            do
            {
                puVar1 = puVar19 + 4;
                uVar12 = *puVar19;
                puVar19 = puVar19 + 1;
                puVar14[4] = *puVar1;
                *puVar14 = uVar12;
                puVar14 = puVar14 + 1;
            } while ((pChData->stMotionAttr).u32MotBaseWdmaAddr != puVar19);
        }
        pChData->stMotionAttr = stMottionAttr;
        DrvIsp_MotionEngineInit(handle,&stMottionAttr);
        MVar8 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType);
        if ((MVar8 != 0) && (stMottionAttr.bRingMode == 0))
        {
            uVar12 = (pChData->stMotionAttr).u32MotBaseRdmaAddr[0];
            (pChData->stMotionAttr).u32MotBaseRdmaAddr[0] = (pChData->stMotionAttr).u32MotBaseWdmaAddr[0];
            (pChData->stMotionAttr).u32MotBaseWdmaAddr[0] = uVar12;
        }
        DrvIsp_NE_EngineInit(handle,&stRotAttr,&stMottionAttr);
    }
    else
    {
        uVar10 = IspLogGetEn();
        if (uVar10 & 0x2)
        {
            CamOsPrintf("%s, line:%d error!\n","Camera3DNR_Init",0x599);
        }
    }
}

void Camera3DNR_DeInit(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u32 i;

    for (i = 0; i < 1; i++)
    {
        DrvIsp_DNREngineDeInit(hIsp, i);
        DrvIsp_DNREngineClockEnable(hIsp, i, 0);
    }

    DrvIsp_DNREngineParallelMode(hIsp, 0);

    DrvIsp_ROTEngineDeInit(hIsp);

    DrvIsp_MotionEngineDeInit(hIsp);

    DrvIsp_NE_EngineDeInit(hIsp);
}

int CameraIsp_StatisticsAllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    int iVar2;
    BufPoolHandle pvVar3;
    BufHandle pvVar4;
    u32 nSize;
    char *pcVar5;
    u32 uVar6;
    u32 uVar7;
    u32 nReqSize;
    bool bCache;
    BufPoolHandle local_34;
    BufPoolHandle local_30;
    BufPoolHandle local_2c[2];

    handle = DrvIsp_GetHandle();
    if ((((pOpenAttr != NULL) && (pChData != NULL)) && ((pChData->tHwStatisticsBufPoolInfo).nMiuAddr == 0)) && (local_34 = pChData->hHwStatisticsBufPoolHandler, local_34 == (BufPoolHandle)0x0))
    {
        bCache = pOpenAttr->ptMemAlloc != NULL;
        local_30 = local_34;
        local_2c[0] = local_34;
        memset(&pChData->tRefStatisticsBuf,0,0x20);
        iVar2 = DrvIsp_HWBufferAllocSize();
        uVar6 = iVar2 + 0xf;
        if ((int)uVar6 < 0)
        {
            uVar6 = iVar2 + 0x1e;
        }
        uVar1 = IspMid_IsFrameMode(pOpenAttr->eMode);
        if (uVar1 == 0)
        {
            nReqSize = ((int)uVar6 >> 4) << 5;
            uVar7 = 2;
        }
        else
        {
            uVar7 = 6;
            nReqSize = (uVar6 & 0xfffffff0) * 6;
        }
        iVar2 = CameraAllocDmaBuffer (pOpenAttr->ptMemAlloc,"ISP_STATIS",nReqSize,(u32 *)&local_34,(u32 *)&local_30 ,(u32 *)local_2c,bCache);
        if (iVar2 == 0)
        {
            memset(local_30,0,nReqSize);
            pvVar3 = (BufPoolHandle)GetMiuSelBoundry();
            DrvIsp_StatisticsMloadMiuSel(handle,(u16)(pvVar3 <= local_2c[0]));
            (pChData->tHwStatisticsBufPoolInfo).nPhysAddr = (u32)local_34;
            (pChData->tHwStatisticsBufPoolInfo).nMiuAddr = (u32)local_2c[0];
            (pChData->tHwStatisticsBufPoolInfo).nBufSize = nReqSize;
            (pChData->tHwStatisticsBufPoolInfo).nVirt = (u32)local_30;
            (pChData->tHwStatisticsBufPoolInfo).nWidth = 0;
            (pChData->tHwStatisticsBufPoolInfo).nHeight = 0;
            (pChData->tHwStatisticsBufPoolInfo).nPitch = 0;
            pvVar3 = BufPoolInit(uVar7,uVar6 & 0xfffffff0,(u32)local_34,(u32)local_30,(u32)local_2c[0]);
            pChData->hHwStatisticsBufPoolHandler = pvVar3;
            if (pvVar3 != (BufPoolHandle)0x0)
            {
                uVar1 = IspMid_IsFrameMode(pOpenAttr->eMode);
                if (uVar1 != 0)
                {
                    return 0;
                }
                pvVar4 = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);
                uVar6 = BufGetMiuAddr(pvVar4);
                uVar7 = BufGetVirtAddr(pvVar4);
                nSize = BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler);
                DrvIsp_HWBufferAssign(handle,uVar6,uVar7,nSize,bCache);
                pvVar4 = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);
                pChData->hRefStatisticsBufHandler = pvVar4;
                uVar6 = BufGetVirtAddr(pvVar4);
                DrvIsp_BufferPtrAssign(handle,uVar6,&pChData->tRefStatisticsBuf);
                return 0;
            }
            pcVar5 = "CameraIsp_StatisticsAllocateBuffer Fail by BufPoolInit is NULL; BUG_ON(1)";
        }
        else
        {
            memset(&pChData->tHwStatisticsBufPoolInfo,0,0x1c);
            pcVar5 = "CameraIsp_StatisticsAllocateBuffer Fail by ISP_STAT is NULL; BUG_ON(1)";
        }
        CamOsPanic(pcVar5);
    }
    return -1;
}

int CameraIsp_StatisticsReleaseBuffer(IspMidChData_t *pChData)
{
    u32 nMiuAddr;
    int iVar1;

    if (pChData == NULL)
    {
        iVar1 = -1;
    }
    else
    {
        if (pChData->hHwStatisticsBufPoolHandler != (BufPoolHandle)0x0)
        {
            BufPoolRelease(pChData->hHwStatisticsBufPoolHandler);
            pChData->hHwStatisticsBufPoolHandler = (BufPoolHandle)0x0;
        }
        nMiuAddr = (pChData->tHwStatisticsBufPoolInfo).nMiuAddr;
        iVar1 = 0;
        if (nMiuAddr != 0)
        {
            CameraFreeDmaBuffer(nMiuAddr,(pChData->tHwStatisticsBufPoolInfo).nVirt, (pChData->tHwStatisticsBufPoolInfo).nBufSize);
            memset(&pChData->tHwStatisticsBufPoolInfo,0,0x1c);
            iVar1 = 0;
        }
    }
    return iVar1;
}

int CameraMload_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    u8 uVar1;
    MLOAD_HANDLE pvVar2;
    int iVar3;
    u32 uVar4;

    if ((pOpenAttr != NULL) && (pChData != NULL))
    {
        IspMLoadSetMemAllocator((MloadMemAllocator_t *)pOpenAttr->ptMemAlloc);
        pvVar2 = IspMLoadInit();
        pChData->hMload = pvVar2;
        if (pvVar2 != (MLOAD_HANDLE)0x0)
        {
            uVar1 = IspMid_IsFrameMode(pOpenAttr->eMode);
            if (uVar1 == 0)
            {
                iVar3 = IspMLoadNextFrame(pChData->hMload);
                pChData->nMloadBufID = iVar3;
                if (iVar3 == -1)
                {
                    uVar4 = IspLogGetEn();
                    if (uVar4 & 0x2)
                    {
                        CamOsPrintf("Mload out of memory.\n");
                    }
                    CamOsPanic("CameraMload_Init Fail by Memory allocate is FAIL; BUG_ON(1)");
                    return -1;
                }
            }
            return 0;
        }
        uVar4 = IspLogGetEn();
        if (uVar4 & 0x2)
        {
            CamOsPrintf("Mload IspMLoadInit FAIL.\n");
        }
    }
    return -1;
}

int CameraMload_DeInit(IspMidChData_t *pChData)
{
    if (!pChData)
        return -1;

    if (!IspMid_IsFrameMode(pChData->eRunningMode) && (pChData->nMloadBufID >= 0))
        IspMLoadFreeFrame(pChData->hMload, pChData->nMloadBufID);

    IspMLoadDeInit(pChData->hMload);
    pChData->hMload = NULL;

    return 0;
}

void CameraIsp_3A_FrameCntInit(IspMidChData_t *pChData, u32 nSerialCh)
{
    Cus3AEnable_t stCus3AEn;

    if (!pChData)
        return;

    {
        u32 uMaxSG;

        uMaxSG = (pChData->tSrInfo.nAEGainDelay < pChData->tSrInfo.nAEShutterDelay) ? pChData->tSrInfo.nAEShutterDelay : pChData->tSrInfo.nAEGainDelay;

        if (uMaxSG)
        {
            pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff = uMaxSG - pChData->tSrInfo.nAEShutterDelay;
            pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff = uMaxSG - pChData->tSrInfo.nAEGainDelay;
            pChData->tIsp_3A_FrameCnt.uIspGainFrmCntDiff = uMaxSG - 1;
        }
        else
        {
            pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff = 0;
            pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff = 0;
            pChData->tIsp_3A_FrameCnt.uIspGainFrmCntDiff = 1;
        }
    }

    pChData->tIsp_3A_FrameCnt.uApplyIQFrmCntDiff = 1;

    CameraIsp_GetStatusCus3A(nSerialCh, &stCus3AEn);

    pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal = 3;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe = 7;
    pChData->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames = 3;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAwb = 7;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoIq = 1;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountSetShutter = 1;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountSetGain = 1;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountShadowFrameStart = 2;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountShadowFrameEnd = 2;

    pChData->u64CurVifFrameCnt = 0;
    pChData->u64CtxProcFrameID = 0;
    pChData->u64FDProcFrameID = 0;
    pChData->u32PreFrameCnt = 0;
    pChData->u32CurFrameCnt = 0;

    pChData->u32ApplyIQFsCnt = 0;
    pChData->u32ApplyIQFsLostCnt = 0;
    pChData->u32ApplyIQFeCnt = 0;
    pChData->u32ApplyIQFeLostCnt = 0;
    pChData->u32MloadProcCnt = 0;
    pChData->u32MloadLostCnt = 0;
}

int CameraIspAlgo_GetAeHdrModeBySensorGainShutter(u32 u32ae_gain_ctl_num, u32 u32ae_shutter_ctl_num, MS_U8 eRunningMode, MS_U8 *pu8hdr_mode)
{
    if (IspMid_IsEnableHdrPipe(eRunningMode))
    {
        if ((u32ae_gain_ctl_num == 1) && (u32ae_shutter_ctl_num == 2))
        {
            *pu8hdr_mode = 2;
        }
        else if ((u32ae_gain_ctl_num == 2) && (u32ae_shutter_ctl_num == 1))
        {
            *pu8hdr_mode = 3;
        }
        else if ((u32ae_gain_ctl_num == 2) && (u32ae_shutter_ctl_num == 2))
        {
            *pu8hdr_mode = 1;
        }
    }
    else
    {
        *pu8hdr_mode = 0;
    }

    return 0;
}

int CameraIspAlgo_DoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param)
{
    ISP_AE_HDR_Linear_Conversion_Input_t *pInput = input_param;
    ISP_AE_HDR_Linear_Conversion_Output_t *pOutput = output_param;

    if (pInput->HDRMode)
    {
        pOutput->Shutter = (pInput->Shutter < pInput->MinLongShutter) ? pInput->MinLongShutter : ((pInput->Shutter > pInput->MaxLongShutter) ? pInput->MaxLongShutter : pInput->Shutter);
        pOutput->ShutterHDR = ((pOutput->Shutter << 10) / pInput->HDRExpRatio < pInput->MinShortShutter) ? pInput->MinShortShutter
                            : (((pOutput->Shutter << 10) / pInput->HDRExpRatio > pInput->MaxShortShutter) ? pInput->MaxShortShutter : (pOutput->Shutter << 10) / pInput->HDRExpRatio);

        if (pInput->Shutter > pInput->MaxLongShutter)
            pOutput->SensorGain = pInput->SensorGain * pInput->Shutter / pInput->MaxLongShutter;
        else if (pInput->Shutter < pInput->MinLongShutter)
            pOutput->SensorGain = pInput->SensorGain * pInput->Shutter / pInput->MinLongShutter;
        else
            pOutput->SensorGain = pInput->SensorGain;

        pOutput->SensorGain = (pOutput->SensorGain < pInput->MinLongSensorGain) ? pInput->MinLongSensorGain : ((pOutput->SensorGain > pInput->MaxLongSensorGain) ? pInput->MaxLongSensorGain : pOutput->SensorGain);
        pOutput->SensorGainHDR = pOutput->SensorGain;
    }
    else
    {
        pOutput->Shutter = pInput->Shutter;
        pOutput->SensorGain = pInput->SensorGain;
    }

    return 0;
}

int CameraIspAlgo_DoHdrLinearAeConversion(u32 nVifCh, CameraMode_e eMode, IspMidChData_t *pChData, SensorShutterInfo_t *ptSensorShutterInfo, u32 nSnrGainMin, u32 nSnrGainMax)
{
    AeInfo_t *pAe;
    SensorShutterInfo_t tSensorLongShutterInfo;
    u32 nSnrLongGainMin, nSnrLongGainMax;
    ISP_AE_HDR_Linear_Conversion_Input_t tAeConversionInput;
    ISP_AE_HDR_Linear_Conversion_Output_t tAeConversionOutput;

    if (!pChData || !ptSensorShutterInfo)
    {
        ISPMID_DBG("%s, line:%d error!\n", __FUNCTION__, 1952);
        return -1;
    }

    if (nVifCh > 16)
    {
        ISPMID_DBG("%s, line:%d error!\n", __FUNCTION__, 1958);
        return -1;
    }

    pAe = &pChData->tAe;

    tAeConversionInput.FNx10 = pAe->tAeOutput.FNx10;
    tAeConversionInput.Shutter = pAe->tAeOutput.Shutter;
    tAeConversionInput.SensorGain = pAe->tAeOutput.SensorGain;
    tAeConversionInput.IspGain = pAe->tAeOutput.IspGain;
    tAeConversionInput.ShutterHDR = pAe->tAeOutput.ShutterHDR;
    tAeConversionInput.SensorGainHDR = pAe->tAeOutput.SensorGainHDR;
    tAeConversionInput.IspGainHDR = pAe->tAeOutput.IspGainHDR;

    if (IspMid_IsEnableHdrPipe(eMode))
    {
        CameraIspAlgo_GetAeHdrModeBySensorGainShutter(pChData->tSrInfo.nAEGainCtrlNum, pChData->tSrInfo.nAEShutterCtrlNum, eMode, &tAeConversionInput.HDRMode);
    }
    else
    {
        tAeConversionInput.HDRMode = 0;
    }

    if (tAeConversionInput.HDRMode)
    {
        DrvSensorGetShutterInfo(nVifCh + CameraIsp_GetVifHdrChOffset(), &tSensorLongShutterInfo);
        DrvSensorGetAEMinMaxGain(nVifCh + CameraIsp_GetVifHdrChOffset(), &nSnrLongGainMin, &nSnrLongGainMax);

        pAe->tAeInitParam.shutter_min = tSensorLongShutterInfo.min / 1000;
        pAe->tAeInitParam.shutter_max = tSensorLongShutterInfo.max / 1000;
        pAe->tAeInitParam.shutter_step = tSensorLongShutterInfo.step;
        pAe->tAeInitParam.sensor_gain_min = nSnrLongGainMin;
        pAe->tAeInitParam.sensor_gain_max = nSnrLongGainMax;
        pAe->tAeInitParam.isp_gain = 1024;
        pAe->tAeInitParam.isp_gain_max = IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId) ? 0x3FFF : 0x3FFFF;
        pAe->tAeInitParam.shutterHDRShort_min = ptSensorShutterInfo->min / 1000;
        pAe->tAeInitParam.shutterHDRShort_max = ptSensorShutterInfo->max / 1000;
        pAe->tAeInitParam.shutterHDRShort_step = ptSensorShutterInfo->step;
        pAe->tAeInitParam.sensor_gainHDRShort_min = nSnrGainMin;
        pAe->tAeInitParam.sensor_gainHDRShort_max = nSnrGainMax;

        tAeConversionInput.HDRExpRatio = 10240;
        tAeConversionInput.MaxLongShutter = tSensorLongShutterInfo.max / 1000;
        tAeConversionInput.MinLongShutter = tSensorLongShutterInfo.min / 1000;
        tAeConversionInput.MaxShortShutter = ptSensorShutterInfo->max / 1000;
        tAeConversionInput.MinShortShutter = ptSensorShutterInfo->min / 1000;
        tAeConversionInput.MaxLongSensorGain = nSnrLongGainMax;
        tAeConversionInput.MinLongSensorGain = nSnrLongGainMin;
        tAeConversionInput.MaxShortSensorGain = nSnrGainMax;
        tAeConversionInput.MinShortSensorGain = nSnrGainMin;
    }
    else
    {
        DrvSensorGetShutterInfo(nVifCh, &tSensorLongShutterInfo);
        DrvSensorGetAEMinMaxGain(nVifCh, &nSnrLongGainMin, &nSnrLongGainMax);

        pAe->tAeInitParam.shutter_min = tSensorLongShutterInfo.min / 1000;
        pAe->tAeInitParam.shutter_max = tSensorLongShutterInfo.max / 1000;
        pAe->tAeInitParam.shutter_step = tSensorLongShutterInfo.step;
        pAe->tAeInitParam.sensor_gain_min = nSnrGainMin;
        pAe->tAeInitParam.sensor_gain_max = nSnrLongGainMax;
        pAe->tAeInitParam.isp_gain = 1024;
        pAe->tAeInitParam.isp_gain_max = IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId) ? 0x3FFF : 0x3FFFF;
        pAe->tAeInitParam.shutterHDRShort_min = 0;
        pAe->tAeInitParam.shutterHDRShort_max = 0;
        pAe->tAeInitParam.shutterHDRShort_step = 0;
        pAe->tAeInitParam.sensor_gainHDRShort_min = 0;
        pAe->tAeInitParam.sensor_gainHDRShort_max = 0;

        tAeConversionInput.HDRExpRatio = 0;
        tAeConversionInput.MaxLongShutter = ptSensorShutterInfo->max / 1000;
        tAeConversionInput.MinLongShutter = ptSensorShutterInfo->min / 1000;
        tAeConversionInput.MaxShortShutter = 0;
        tAeConversionInput.MinShortShutter = 0;
        tAeConversionInput.MaxLongSensorGain = nSnrGainMax;
        tAeConversionInput.MinLongSensorGain = nSnrGainMin;
        tAeConversionInput.MaxShortSensorGain = 0;
        tAeConversionInput.MinShortSensorGain = 0;
    }

    if (CameraIspAlgo_DoHdrLinearAeConversionParam(&tAeConversionInput, &tAeConversionOutput) == 0)
    {
        if (tAeConversionInput.HDRMode)
        {
            if (!(g_nIspSkipFuncFlag & 0x1))
            {
                DrvSensorSetUs(nVifCh, tAeConversionOutput.ShutterHDR);
                DrvSensorSetGain(nVifCh, tAeConversionOutput.SensorGainHDR);
            }

            nVifCh += CameraIsp_GetVifHdrChOffset();
        }

        if (!(g_nIspSkipFuncFlag & 0x1))
        {
            DrvSensorSetUs(nVifCh, tAeConversionOutput.Shutter);
            DrvSensorSetGain(nVifCh, tAeConversionOutput.SensorGain);
        }
    }

    return 0;
}

void CameraIspAlgo_3A_IQ_Init(IspMidChData_t *pChData, u32 nSerialCh, SensorShutterInfo_t *pShutterInfo, u32 GainMinInfo, u32 GainMaxInfo, u32 IspGainMax, u32 nFps, u16 IQWidth, u16 IQHeight, u16 Rgain, u16 Ggain, u16 Bgain)
{
    u8 uVar1;
    u32 uVar2;
    u32 uVar3;
    s32 sVar4;
    AeHandle pvVar5;
    AwbHandle pvVar6;
    IqCfgHandle pvVar7;
    u32 uVar8;
    IqInfo_t *__dest;
    int iVar9;
    IQDEBUG_t *__dest_00;
    u64 uVar10;
    MS_U16 local_138[2];
    MS_U32 local_134;
    SensorShutterInfo_t ShutterHdrLongInfo;
    IQDEBUG_t tTempInitIqDbg = {
        .IQ_DEBUG_ENABLE_IQ = 1,
        .IQ_DEBUG_PARALEV = 0,
        .IQ_DEBUG_TBLSCAL = 16,
        .IQ_DEBUG_ISOIND = 16,
        .IQ_DEBUG_LOCWDR_TblSmooth = 10,
        .IQ_DEBUG_IRIDX_THRD_0 = 45,
        .IQ_DEBUG_IRIDX_THRD_1 = 63,
        .IQ_DEBUG_IRIDX_THRD_2 = 71,
        .IQ_DEBUG_IRIDX_THRD_3 = 150,
        .IQ_DEBUG_IRIDX_THRD_4 = 200,
    };
    AeInitParam_t tAeInit;

    if (pChData == NULL)
    {
        uVar2 = IspLogGetEn();
        if (!(uVar2 & 0x2))
        {
            return;
        }
        CamOsPrintf("%s, ch data:NULL\n","CameraIspAlgo_3A_IQ_Init");
        return;
    }
    tAeInit.FNx10 = 0x12;
    tAeInit.Size = 0x5c;
    tAeInit.fps = nFps;
    tAeInit.isp_gain = 0x400;
    tAeInit.isp_gain_max = IspGainMax;
    tAeInit.sensor_gain = (pChData->tSrInfo).u32SensorGainX1024;
    tAeInit.shutter = (pChData->tSrInfo).u32ShutterUs;
    tAeInit.sensor_id[0] = 0;
    uVar2 = CameraIsp_GetVifChBySensorId(pChData);
    uVar1 = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
    if (uVar1 == 0)
    {
        tAeInit.shutterHDRShort_min = 0;
        tAeInit.shutter_min = (MS_U16)(pShutterInfo->min / 1000);
        ShutterHdrLongInfo.max = pShutterInfo->max;
        tAeInit.shutter_step = pShutterInfo->step;
        tAeInit.shutterHDRShort_step = 0;
        tAeInit.shutterHDRShort_max = 0;
        tAeInit.sensor_gainHDRShort_max = 0;
        tAeInit.sensor_gain_min = (MS_U16)GainMinInfo;
        tAeInit.sensor_gainHDRShort_min = tAeInit.shutterHDRShort_min;
        tAeInit.sensor_gain_max = GainMaxInfo;
    }
    else
    {
        uVar3 = DrvIsp_Vif_GetHdrChOffset();
        sVar4 = DrvSensorGetShutterInfo(uVar3 + uVar2,&ShutterHdrLongInfo);
        if (sVar4 != 0)
        {
            return;
        }
        uVar3 = DrvIsp_Vif_GetHdrChOffset();
        sVar4 = DrvSensorGetAEMinMaxGain(uVar3 + uVar2,(u32 *)local_138,&local_134);
        if (sVar4 != 0)
        {
            return;
        }
        tAeInit.sensor_gain_max = local_134;
        tAeInit.shutter_min = (MS_U16)(ShutterHdrLongInfo.min / 1000);
        tAeInit.shutter_step = ShutterHdrLongInfo.step;
        tAeInit.shutterHDRShort_min = (MS_U16)(pShutterInfo->min / 1000);
        tAeInit.shutterHDRShort_max = pShutterInfo->max / 1000;
        tAeInit.shutterHDRShort_step = pShutterInfo->step;
        tAeInit.sensor_gain_min = local_138[0];
        tAeInit.sensor_gainHDRShort_min = (MS_U16)GainMinInfo;
        tAeInit.sensor_gainHDRShort_max = GainMaxInfo;
    }
    tAeInit.shutter_max = ShutterHdrLongInfo.max / 1000;
    g_IspAlgoInput.ae.tAEDebug = &(pChData->tAe).tAeDbg;
    (pChData->tAe).tAeDbg.AE_DEBUG_ENABLE_AE = 1;
    (pChData->tAe).tAeDbg.AE_DEBUG_LEVEL = 0;
    g_IspAlgoInput.ae.AvgBlkX = (MS_U32)(pChData->tIspAttr).tAeWin.u2BlkNum_x;
    g_IspAlgoInput.ae.AvgBlkY = (MS_U32)(pChData->tIspAttr).tAeWin.u2BlkNum_y;
    (pChData->tAe).tAeOutput.FNx10 = 0x12;
    (pChData->tAe).tAeOutput.CurYx10 = 100;
    (pChData->tAe).tAeOutput.IspGain = 0x400;
    (pChData->tAe).tAeOutput.IspGainHDR = 0x400;
    (pChData->tAe).tAeOutput.Shutter = 300;
    (pChData->tAe).tAeOutput.SensorGain = 0x400;
    (pChData->tAe).tAeOutput.ShutterHDR = 0x1e;
    (pChData->tAe).tAeOutput.SensorGainHDR = 0x400;
    ISPMID_DBG("AeInit ==> Init Fps = %4u\n", tAeInit.fps);
    pvVar5 = AeInit(pChData->sIspCfgDbgHnd,&tAeInit,&g_IspAlgoInput.ae,&(pChData->tAe).tAeOutput);
    g_IspAlgoInput.awb.tAWBDebug = &(pChData->tAwb).tAwbDbg;
    (pChData->tAe).hAe = pvVar5;
    (pChData->tAwb).tAwbDbg.AWB_DEBUG_AWB_ENABLE = 1;
    (pChData->tAwb).tAwbDbg.AWB_DEBUG_LEVEL = 0;
    if (((Rgain - 0x400U < 0x1c00) && (Ggain - 0x400U < 0x1c00)) && (Bgain - 0x400U < 0x1c00))
    {
        g_IspAlgoInput.awb.InitGgain = Ggain;
        g_IspAlgoInput.awb.InitRgain = Rgain;
        g_IspAlgoInput.awb.InitBgain = Bgain;
    }
    else
    {
        g_IspAlgoInput.awb.InitRgain = 0x400;
        g_IspAlgoInput.awb.InitGgain = 0x400;
        g_IspAlgoInput.awb.InitBgain = 0x400;
    }
    __dest_00 = &pChData->tIq[0].tIqDbg;
    pvVar6 = AwbInit(pChData->sIspCfgDbgHnd,&g_IspAlgoInput.awb,&(pChData->tAwb).tAwbOutput);
    (pChData->tAwb).hAwb = pvVar6;
    pChData->ntIq_active_index = 0;
    memcpy(__dest_00,&tTempInitIqDbg,0x98);
    g_IspAlgoInput.iq.nSize = 0x80;
    g_IspAlgoInput.iq.nTotalGain = 0x400;
    g_IspAlgoInput.iq.nIspGain = (pChData->tAe).tAeOutput.IspGain;
    g_IspAlgoInput.iq.nIspGainHDR = (pChData->tAe).tAeOutput.IspGainHDR;
    g_IspAlgoInput.iq.nAwbRx1024 = 0x400;
    g_IspAlgoInput.iq.nAwbGx1024 = 0x400;
    g_IspAlgoInput.iq.nChipTemp = 0x24;
    g_IspAlgoInput.iq.nSensorTemp = 0x24;
    g_IspAlgoInput.iq.nColorTemp = 0x16a8;
    g_IspAlgoInput.iq.nCropSizeW = (MS_U32)IQWidth;
    g_IspAlgoInput.iq.nAwbBx1024 = 0x400;
    g_IspAlgoInput.iq.nWdrRatiox1024 = 0x400;
    g_IspAlgoInput.iq.nCropSizeH = (MS_U32)IQHeight;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[0] = 0x400;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[1] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[4] = 0x400;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[5] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[8] = 0x400;
    g_IspAlgoInput.iq.pNE0 = &pChData->IqNE0;
    g_IspAlgoInput.iq.pDefog = &pChData->Defog;
    g_IspAlgoInput.iq.pHDRDyn = &pChData->IqHDR;
    g_IspAlgoInput.iq.nIrindex = 0;
    g_IspAlgoInput.iq.nAvgBlkX = 0x10;
    g_IspAlgoInput.iq.nAvgBlkY = 0x10;
    g_IspAlgoInput.iq.tAvgs = NULL;
    g_IspAlgoInput.iq.pHdrStats = NULL;
    g_IspAlgoInput.iq.nMultiLS_CaliCCMUpdate = MS_FALSE;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[2] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[3] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[6] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[7] = 0;
    g_IspAlgoInput.iq.tIQDebug = __dest_00;
    uVar1 = IspMid_IsRGBIRType((pChData->tIspAttr).eSnrRgbIrId);
    if (uVar1 == 0)
    {
        uVar1 = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
        if (uVar1 == 0)
        {
            if ((pChData->tIspAttr).eHdrType - eIspHDRType_VC < 4)
            {
                g_IspAlgoInput.iq.nMode = IQ_MODE_HDR_EMBED;
            }
            else
            {
                g_IspAlgoInput.iq.nMode = IQ_MODE_NORMAL;
            }
        }
        else
        {
            g_IspAlgoInput.iq.nMode = IQ_MODE_HDR;
        }
    }
    else
    {
        g_IspAlgoInput.iq.nMode = IQ_MODE_RGBIR;
    }
    pvVar7 = IqInit(pChData->sIspCfgDbgHnd,&g_IspAlgoInput.iq,&pChData->tIq[0].tIqOutput);
    pChData->tIq[0].hIq = pvVar7;
    memset(&pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg,0,0x2c);
    uVar8 = pChData->ntIq_active_index;
    pChData->tIq[uVar8].tIqOutput.tIsp.Shd.wbg.r_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nRgain;
    pChData->tIq[uVar8].tIqOutput.tIsp.Shd.wbg.gr_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nGrgain;
    pChData->tIq[uVar8].tIqOutput.tIsp.Shd.wbg.gb_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nGbgain;
    pChData->tIq[uVar8].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nBgain;
    uVar10 = (((u64)((u32)(uVar8 + 1) % (u32)(3)) << 32) | ((u32)(uVar8 + 1) / (u32)(3)));
    iVar9 = (int)(uVar10 >> 0x20);
    do
    {
        __dest = pChData->tIq + iVar9;
        iVar9 = iVar9 + 1;
        memcpy(__dest,pChData->tIq + pChData->ntIq_active_index,0x7310);
    } while (iVar9 != 3);
}

void CameraIspAlgo_3A_IQ_DeInit(IspMidChData_t *pChData)
{
    u32 uloop;

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    AeRelease(pChData->tAe.hAe);
    pChData->tAe.hAe = NULL;

    AwbRelease(pChData->tAwb.hAwb);
    pChData->tAwb.hAwb = NULL;

    pChData->ntIq_active_index = 0;
    pChData->ntIqPerFrame_active_index = 0;
    IqRelease(pChData->tIq[pChData->ntIq_active_index].hIq);
    pChData->tIq[pChData->ntIq_active_index].hIq = NULL;
    for (uloop = pChData->ntIq_active_index + 1; uloop < 3; uloop++)
    {
        pChData->tIq[uloop].hIq = NULL;
    }
}

void CameraIspAlgo_SnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
}

void CameraIspAlgo_RoseSnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
}

void CameraIspAlgo_IQ_SizeConfig(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    MS_CAM_MIRRORFLIPTYPE tMirrorFlipType;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    MS_U8 u8IsEnableROT;

    u8IsEnableROT = ((ptIspAttr->eIspRotType == eIspRotationType_90) || (ptIspAttr->eIspRotType == eIspRotationType_270) || (ptIspAttr->eIspRotType == eIspRotationType_90_Mirror) || (ptIspAttr->eIspRotType == eIspRotationType_270_Mirror)) ? 1 : 0;

    DrvIsp_Init_Cfg_CameraOpen(hIsp, ptIspAttr->u16IQWidth, ptIspAttr->u16IQHeight, u8IsEnableROT);

    switch (ptIspAttr->eIspRotType)
    {
    case eIspRotationType_0:
    default:
        tMirrorFlipType.eMirrorFlip = CAMSENSOR_M0F0R0;
        break;
    case eIspRotationType_90:
    case eIspRotationType_270:
        tMirrorFlipType.eMirrorFlip = CAMSENSOR_M0F0R1;
        break;
    case eIspRotationType_180:
        tMirrorFlipType.eMirrorFlip = CAMSENSOR_M1F1R0;
        break;
    case eIspRotationType_Mirror:
        tMirrorFlipType.eMirrorFlip = CAMSENSOR_M1F0R0;
        break;
    case eIspRotationType_Flip:
        tMirrorFlipType.eMirrorFlip = CAMSENSOR_M0F1R0;
        break;
    case eIspRotationType_90_Mirror:
    case eIspRotationType_270_Mirror:
        tMirrorFlipType.eMirrorFlip = CAMSENSOR_M1F0R1;
        break;
    }

    DrvAlgo_IF_IQ_SetMirrorFlip(pChData->tIq[pChData->ntIq_active_index].hIq, &tMirrorFlipType);
}

void CameraIspAlgo_3A_StatisticInit(IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (hIsp)
        DrvIsp_3A_StatisticConfig(hIsp, ptIspAttr);
}

void CameraIspAlgo_3A_StatisticDeInit(void)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (hIsp)
        DrvIsp_3A_StatisticDisable(hIsp);
}


static int CameraIspAlgo_WDR_AllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, u32 nWidth, u32 nHeight)
{
    u32 nPhysAddr = 0;
    u32 nVirtAddr = 0;
    u32 nMiuAddr = 0;
    u32 nReqSize = IspMLoadGetWdrSize();

    memset(&pChData->tIspWdrBuf, 0, sizeof(FrameBufferInfo_t));

    if (CameraAllocDmaBuffer(pOpenAttr->ptMemAlloc, "ISP_WDR", nReqSize, &nPhysAddr, &nVirtAddr, &nMiuAddr, 1) == -1)
    {
        ISPMID_ERR("Failed to allocate physical memory, req size = 0x%X\n", nReqSize);
        return -1;
    }

    pChData->tIspWdrBuf.nVirt = nVirtAddr;
    pChData->tIspWdrBuf.nPhysAddr = nPhysAddr;
    pChData->tIspWdrBuf.nMiuAddr = nMiuAddr;
    pChData->tIspWdrBuf.nBufSize = nReqSize;
    pChData->tIspWdrBuf.nWidth = nWidth;
    pChData->tIspWdrBuf.nHeight = nHeight;
    pChData->tIspWdrBuf.nPitch = 0;

    return 0;
}

static int CameraIspAlgo_WDR_ReleaseBuffer(IspMidChData_t *pChData)
{
    if ((pChData->tIspWdrBuf).nMiuAddr != 0)
    {
        CameraFreeDmaBuffer((pChData->tIspWdrBuf).nPhysAddr,(pChData->tIspWdrBuf).nVirt, (pChData->tIspWdrBuf).nBufSize);
    }
    memset(&pChData->tIspWdrBuf,0,0x1c);
    return 0;
}

static void CameraIspAlgo_WDR_Init(IspMidChData_t *pChData, u32 nWidth, u32 nHeight)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    u32 uVar2;
    char *pcVar3;
    u32 uVar4;

    handle = DrvIsp_GetHandle();
    if ((pChData == NULL) || (handle == (ISP_DRV_HANDLE)0x0))
    {
        uVar2 = IspLogGetEn();
        if (!(uVar2 & 0x2))
        {
            return;
        }
        pcVar3 = "%s ch data:NULL\n";
    }
    else
    {
        if (((pChData->tIspWdrBuf).nPhysAddr != 0) && (uVar2 = (pChData->tIspWdrBuf).nMiuAddr, uVar2 != 0))
        {
            uVar4 = GetMiuSelBoundry();
            DrvIsp_Statistics1MiuSel(handle,(u16)(uVar4 <= uVar2));
            DrvIsp_WDRSetWdrMloadBuffer(handle,(pChData->tIspWdrBuf).nMiuAddr + 0xf & 0x7ffffff0);
            DrvIsp_WDRSetWdrLocalSizeEX(handle,(u16)nWidth,(u16)nHeight,3,3);
            uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
            DrvIsp_WDRMultipleFrameEnable(handle,uVar1 == 1);
            return;
        }
        uVar2 = IspLogGetEn();
        if (!(uVar2 & 0x2))
        {
            return;
        }
        pcVar3 = "%s Addr is NULL.\n";
    }
    CamOsPrintf(pcVar3,"CameraIspAlgo_WDR_Init");
}

void CameraIspAlgo_WDR_DeInit(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pChData || !hIsp)
    {
        ISPMID_ERR("%s ch data:NULL\n", __FUNCTION__);
        return;
    }

    DrvIsp_Statistics1MiuSel(hIsp, 0);
    DrvIsp_WDRSetWdrMloadBuffer(hIsp, 0);
    DrvIsp_WDRSetWdrLocalSizeEX(hIsp, 0, 0, 3, 3);
    DrvIsp_WDRMultipleFrameEnable(hIsp, 0);
}

void CameraIspAlgo_3A_ConfigBackup(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (!pChData)
        return;

    memcpy(&g_tIspAttrBackup.tAfWin, &ptIspAttr->tAfWin, sizeof(IspAfWin_t));
}

void CameraIspAlgo_3A_ConfigRestore(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspAfWin_t *ptOld = &g_tIspAttrBackup.tAfWin;
    ISP_AF_WIN tAfWin;
    u32 u32InWidth, u32InHeight;
    int i, j;

    if (!pChData || (ptIspAttr->bCameraReOpen != 1) || !(pChData->nFlagCus3A & 0x10))
        return;

    u32InWidth = ptIspAttr->tAfWin.u32InWidth;
    u32InHeight = ptIspAttr->tAfWin.u32InHeight;

    if (((u32InWidth < ptOld->u32InWidth) || (u32InHeight < ptOld->u32InHeight)) && (ptOld->u16AfRoiMode == 1))
    {
        u32 ulAfWinY[16][2] = {{0}};

        if ((ptOld->u16VerticalBlockNum < 1) || (ptOld->u16VerticalBlockNum > 16))
            return;

        for (i = 0; i < ptOld->u16VerticalBlockNum; i++)
        {
            ulAfWinY[i][0] = (ptOld->AfSubWin[i].y_start * u32InHeight) >> 10;
            ulAfWinY[i][1] = (ptOld->AfSubWin[i].y_end * u32InHeight) >> 10;
        }

        for (i = 0; i < ptOld->u16VerticalBlockNum; i++)
        {
            for (j = 0; j < ptOld->u16VerticalBlockNum; j++)
            {
                if ((i == j) || !ulAfWinY[j][0] || !ulAfWinY[j][1])
                    continue;

                if (((ulAfWinY[i][0] >= ulAfWinY[j][0]) && (ulAfWinY[i][0] <= ulAfWinY[j][1]))
                    || ((ulAfWinY[i][1] >= ulAfWinY[j][0]) && (ulAfWinY[i][1] <= ulAfWinY[j][1])))
                {
                    CamOsPrintf("<%s> Warning!! Old AF window is overlapped!! (%d, %d; %d, %d)\r\n", __func__, ulAfWinY[i][0], ulAfWinY[i][1], ulAfWinY[j][0], ulAfWinY[j][1]);
                    return;
                }
            }
        }
    }

    memcpy(&ptIspAttr->tAfWin, ptOld, sizeof(IspAfWin_t));
    ptIspAttr->tAfWin.u32InWidth = u32InWidth;
    ptIspAttr->tAfWin.u32InHeight = u32InHeight;

    DrvIsp_SetAfROIMode(hIsp, ptIspAttr->tAfWin.u16AfRoiMode, ptIspAttr->tAfWin.u16VerticalBlockNum);

    for (i = 0; i < 16; i++)
    {
        tAfWin.x_start = (ptIspAttr->tAfWin.u32InWidth * ptIspAttr->tAfWin.AfSubWin[i].x_start) >> 10;
        tAfWin.x_end = (ptIspAttr->tAfWin.u32InWidth * ptIspAttr->tAfWin.AfSubWin[i].x_end) >> 10;
        tAfWin.y_start = (ptIspAttr->tAfWin.u32InHeight * ptIspAttr->tAfWin.AfSubWin[i].y_start) >> 10;
        tAfWin.y_end = (ptIspAttr->tAfWin.u32InHeight * ptIspAttr->tAfWin.AfSubWin[i].y_end) >> 10;
        DrvIsp_SetAfWin(hIsp, &tAfWin, i);
    }
}

void CameraIspAlgo_3A_ConfigCheck(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (pChData && pChData->bChEnabled)
        ptIspAttr->bCameraReOpen = 1;
}

void CameraIspAlgo_3A_IQ_Config(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (!pChData || !ptIspAttr)
        return;

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

        if (hIsp)
            DrvIsp_AWB_SwitchHwBuffForHdrPipe(hIsp, 1);
    }

    CameraIspAlgo_IQ_SizeConfig(nSerialCh, pChData, ptIspAttr);
    CameraIspAlgo_3A_StatisticInit(pChData, ptIspAttr);
}

void CameraIspAlgo_3A_IQ_LoadApiBin(u32 nSerialCh)
{
}

void CameraIspAlgo_DoAe(ISP_DRV_HANDLE isp_drv_handle, IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    AeInfo_t *pAe = &pChData->tAe;
    AeInput_t *ptAeInput = &g_IspAlgoInput.ae;
    static unsigned int bkfps = 0;
    unsigned int nVifCh;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData);

    ptAeInput->AvgBlkX = pChData->tIspAttr.tAeWin.u2BlkNum_x;
    ptAeInput->AvgBlkY = pChData->tIspAttr.tAeWin.u2BlkNum_y;
    ptAeInput->FNx10 = pAe->tAeOutput.FNx10;
    ptAeInput->PreCurYx10 = pAe->tAeOutput.CurYx10;
    ptAeInput->Shutter = pAe->tAeOutput.Shutter;
    ptAeInput->SensorGain = pAe->tAeOutput.SensorGain;
    ptAeInput->IspGain = pAe->tAeOutput.IspGain;
    ptAeInput->ShutterHDR = pAe->tAeOutput.ShutterHDR;
    ptAeInput->SensorGainHDR = pAe->tAeOutput.SensorGainHDR;
    ptAeInput->IspGainHDR = pAe->tAeOutput.IspGainHDR;

    CameraIspAlgo_GetAeHdrModeBySensorGainShutter(pChData->tSrInfo.nAEGainCtrlNum, pChData->tSrInfo.nAEShutterCtrlNum, pChData->eRunningMode, &ptAeInput->HDRMode);

    ptAeInput->Size = sizeof(AeInput_t);
    ptAeInput->avgs = ptStats->pAE0;
    ptAeInput->avgs1 = NULL;
    ptAeInput->hist1 = ptStats->pHisto0;
    ptAeInput->hist2 = NULL;
    ptAeInput->histIR = ptStats->pRGBIR;
    ptAeInput->tAEDebug = &pAe->tAeDbg;

    if (pChData->nCtrlFlag & 0x10)
    {
        if (!(pChData->nFlagCus3A & 0x2))
        {
            DrvSensorGetFPS(pChData->nSensorID, &ptAeInput->CurFPS);

            DoAe(pAe->hAe, ptAeInput, &pAe->tAeOutput);

            CameraIsp_SensorShutterGainCompensation(nVifCh, pChData);

            if (pAe->tAeOutput.DebandFPS)
            {
                if (pAe->tAeOutput.DebandFPS != ptAeInput->CurFPS)
                {
                    bkfps = ptAeInput->CurFPS;
                    CameraDebugSetSensorFPS(nVifCh, pAe->tAeOutput.DebandFPS);
                }
            }
            else
            {
                if (bkfps)
                {
                    CameraDebugSetSensorFPS(nVifCh, bkfps);
                    bkfps = 0;
                }
            }
        }
    }

    DrvIsp_SaveDebugValue(isp_drv_handle, pAe->tAeOutput.SensorGain >> 6);
}

void CameraIspAlgo_DoAwb(IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    AeInfo_t *pAe;
    AwbInfo_t *pAwb;
    IqInfo_t *pIq;
    AwbInput_t *ptAwbInput;

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    pAe = &pChData->tAe;
    pAwb = &pChData->tAwb;
    pIq = &pChData->tIq[pChData->ntIq_active_index];
    ptAwbInput = &g_IspAlgoInput.awb;

    ptAwbInput->nSize = sizeof(AwbInput_t);
    ptAwbInput->nBV = pAe->tAeOutput.i4BVx16384;
    ptAwbInput->CurYx10 = pAe->tAeOutput.CurYx10;
    ptAwbInput->tBlock.u2BlkNum_x = pChData->tIspAttr.tAwbWin.u2BlkNum_x;
    ptAwbInput->tBlock.u2BlkNum_y = pChData->tIspAttr.tAwbWin.u2BlkNum_y;
    ptAwbInput->tBlock.u2BlkVaild_x = 4;
    ptAwbInput->tBlock.u2BlkVaild_y = 2;
    ptAwbInput->tBlock.u2BlkValidLowLux_x = 10;
    ptAwbInput->tBlock.u2BlkValidLowLux_y = 8;
    ptAwbInput->tCrop.x_start = 1;
    ptAwbInput->tCrop.y_start = 1;
    ptAwbInput->tCrop.width = pChData->tIspAttr.u16IQWidth;
    ptAwbInput->tCrop.height = pChData->tIspAttr.u16IQHeight;
    ptAwbInput->pAwbStatis = ptStats->pAWB;
    ptAwbInput->tAWBDebug = &pAwb->tAwbDbg;
    ptAwbInput->nFrameCount = pChData->nFrameCount;
    ptAwbInput->nColorToGrayFlag = pIq->tIqOutput.nColorToGrayFlag;
    ptAwbInput->nGrayToColorFlag = pIq->tIqOutput.nGrayToColorFlag;

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ptAwbInput->HDRMode = 1;
        ptAwbInput->pAwbStatisShort = ptStats->pAWB_short_frame;
    }
    else
    {
        ptAwbInput->HDRMode = 0;
        ptAwbInput->pAwbStatisShort = NULL;
    }

    if (pChData->nCtrlFlag & 0x20)
    {
        if (!(pChData->nFlagCus3A & 0x8))
        {
            DoAwb(pAwb->hAwb, ptAwbInput, &pAwb->tAwbOutput);
        }
    }
}

static void CameraISP_SyncIqDirtyShd(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx)
{
    IqInfo_t *pIqSrc, *pIqDst;
    u32 uIqActIdx = pChData->ntIq_active_index;
    u32 uIqIdx, uItemIdx, uIqBufCnt = 3;

    if (eTblIdx & E_CAMERA_UPDATE_IQTBL_ISP)
    {
        pIqDst = &pChData->tIq[uIqActIdx];
        memset(pIqDst->tIqOutput.tIsp.dirtyShd, 0, sizeof(pIqDst->tIqOutput.tIsp.dirtyShd));
        for (uIqIdx = 0; uIqIdx < uIqBufCnt; uIqIdx++)
        {
            pIqSrc = &pChData->tIq[uIqIdx];
            for (uItemIdx = 0; uItemIdx < SHAD_ISP_BLKMAX; uItemIdx++)
            {
                pIqDst->tIqOutput.tIsp.dirtyShd[uItemIdx] |= pIqSrc->tIqOutput.tIsp.dirtyShd[uItemIdx];
            }
        }
    }

    if (eTblIdx & E_CAMERA_UPDATE_IQTBL_MLOAD)
    {
        pIqDst = &pChData->tIq[uIqActIdx];
        memset(pIqDst->tIqOutput.tMload.dirtyShd, 0, sizeof(pIqDst->tIqOutput.tMload.dirtyShd));
        for (uIqIdx = 0; uIqIdx < uIqBufCnt; uIqIdx++)
        {
            pIqSrc = &pChData->tIq[uIqIdx];
            for (uItemIdx = 0; uItemIdx < IspMLoadGetMaxShdId() + 1; uItemIdx++)
            {
                pIqDst->tIqOutput.tMload.dirtyShd[uItemIdx] |= pIqSrc->tIqOutput.tMload.dirtyShd[uItemIdx];
            }
        }
    }
}

static void CameraISP_UpdateIqDirtyShd(IspMidChData_t *pChData)
{
    IqInfo_t *pIqDst = &pChData->tIq[pChData->ntIq_active_index];

    memcpy(pIqDst->tIqOutput.tIsp.dirtyShd, pIqDst->tIqOutput.tIsp.dirty, sizeof(pIqDst->tIqOutput.tIsp.dirtyShd));

    memcpy(pIqDst->tIqOutput.tMload.dirtyShd, pIqDst->tIqOutput.tMload.dirty, sizeof(pIqDst->tIqOutput.tMload.dirtyShd));
}

static void CameraISP_UpdateIqShdPerFrame(IspMidChData_t *pChData)
{
    HalIspRegShadowPerFrame_t *pIqSrc, *pIqDst;

    pIqSrc = &pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.ShdPerFrame;

    pIqDst = &pChData->tIqShdPerFrame[pChData->ntIqPerFrame_active_index];

    memcpy(pIqDst, pIqSrc, sizeof(HalIspRegShadowPerFrame_t));
}

static void CameraISP_UpdateIqTableISP(IqInfo_t *pIqDst, IqInfo_t *pIqSrc)
{
    memcpy(&pIqDst->tIqOutput.tIsp, &pIqSrc->tIqOutput.tIsp, sizeof(DrvIspShd_t));
}

static void CameraISP_UpdateIqTableSCL(IqInfo_t *pIqDst, IqInfo_t *pIqSrc)
{
    memcpy(&pIqDst->tIqOutput.tScl, &pIqSrc->tIqOutput.tScl, sizeof(DrvSclShd_t));
}

static void CameraISP_UpdateIqTableMload(IqInfo_t *pIqDst, IqInfo_t *pIqSrc)
{
    int eStartId = 0, eEndId;
    int eMloadId;
    void *pmload_addr_src, *pmload_addr_dst;
    u32 ubuffer_size;

    eEndId = IspMLoadGetMaxShdId();

    for (; eStartId <= eEndId; eStartId++)
    {
        if (pIqDst->tIqOutput.tMload.dirtyShd[eStartId])
        {
            eMloadId = IspMLoadConvertIDs(eStartId);

            pmload_addr_src = IspMLoadConvertBuffAddr(eMloadId, &pIqSrc->tIqOutput.tMload);
            pmload_addr_dst = IspMLoadConvertBuffAddr(eMloadId, &pIqDst->tIqOutput.tMload);
            ubuffer_size = IspMLoadGetSize(eMloadId);

            if (pmload_addr_src && pmload_addr_dst && ubuffer_size)
            {
                memcpy(pmload_addr_dst, pmload_addr_src, ubuffer_size);
            }
        }
    }
}

static void CameraISP_UpdateIqTable(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx)
{
    IqInfo_t *pIqSrc, *pIqDst;

    if (pChData->ntIq_active_index == 0)
        pIqSrc = &pChData->tIq[2];
    else
        pIqSrc = &pChData->tIq[pChData->ntIq_active_index - 1];

    pIqDst = &pChData->tIq[pChData->ntIq_active_index];

    if (eTblIdx & E_CAMERA_UPDATE_IQTBL_ISP)
    {
        CameraISP_UpdateIqTableISP(pIqDst, pIqSrc);

        pIqDst->tIqOutput.nColorToGrayFlag = pIqSrc->tIqOutput.nColorToGrayFlag;
        pIqDst->tIqOutput.nGrayToColorFlag = pIqSrc->tIqOutput.nGrayToColorFlag;
        pIqDst->tIqOutput.u16HDRExpRatio = pIqSrc->tIqOutput.u16HDRExpRatio;
    }

    CameraISP_SyncIqDirtyShd(pChData, eTblIdx);

    if (eTblIdx & E_CAMERA_UPDATE_IQTBL_SCL)
    {
        CameraISP_UpdateIqTableSCL(pIqDst, pIqSrc);
    }

    if (eTblIdx & E_CAMERA_UPDATE_IQTBL_MLOAD)
    {
        CameraISP_UpdateIqTableMload(pIqDst, pIqSrc);
    }
}

void CameraIspAlgo_DoIq(IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    u32 i;
    AeInfo_t *pAe;
    AwbInfo_t *pAwb;
    IqInfo_t *pIq;
    IqInput_t *ptIqInput;

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    pAe = &pChData->tAe;
    pAwb = &pChData->tAwb;
    pIq = &pChData->tIq[pChData->ntIq_active_index];
    ptIqInput = &g_IspAlgoInput.iq;

    if ((pAwb->tAwbOutput.tGain.nRgain >= 0x2000) || (pAwb->tAwbOutput.tGain.nGrgain >= 0x2000)
        || (pAwb->tAwbOutput.tGain.nGbgain >= 0x2000)
        || (pAwb->tAwbOutput.tGain.nBgain >= 0x2000))
    {
        ISPMID_DBG("[%s] Gain out of range\n", __FUNCTION__);
    }

    memset(&pIq->tIqOutput.tIsp.Shd.wbg, 0, sizeof(pIq->tIqOutput.tIsp.Shd.wbg));
    pIq->tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
    pIq->tIqOutput.tIsp.Shd.wbg.r_gain = pAwb->tAwbOutput.tGain.nRgain;
    pIq->tIqOutput.tIsp.Shd.wbg.gr_gain = pAwb->tAwbOutput.tGain.nGrgain;
    pIq->tIqOutput.tIsp.Shd.wbg.gb_gain = pAwb->tAwbOutput.tGain.nGbgain;
    pIq->tIqOutput.tIsp.Shd.wbg.b_gain = pAwb->tAwbOutput.tGain.nBgain;

    ptIqInput->nSize = sizeof(IqInput_t);
    ptIqInput->nFrameCount = pChData->nFrameCount;
    ptIqInput->nBV = pAe->tAeOutput.i4BVx16384;
    ptIqInput->nGMBlendRatio = pAe->tAeOutput.GMBlendRatio;
    ptIqInput->nTotalGain = (pAe->tAeOutput.SensorGain * pAe->tAeOutput.IspGain + 512) >> 10;
    ptIqInput->nIspGain = pAe->tAeOutput.IspGain;
    ptIqInput->nIspGainHDR = pAe->tAeOutput.IspGainHDR;
    ptIqInput->nChipTemp = ms_get_temp();
    ptIqInput->nSensorTemp = 36;
    ptIqInput->nColorTemp = pAwb->tAwbOutput.nColorTmp;
    ptIqInput->nAwbRx1024 = pAwb->tAwbOutput.tGain.nRgain;
    ptIqInput->nAwbGx1024 = pAwb->tAwbOutput.tGain.nGrgain;
    ptIqInput->nAwbBx1024 = pAwb->tAwbOutput.tGain.nBgain;
    ptIqInput->nWdrRatiox1024 = 1024;
    ptIqInput->nIrindex = 0;
    ptIqInput->nCropSizeW = pChData->tIspAttr.u16IQWidth;
    ptIqInput->nCropSizeH = pChData->tIspAttr.u16IQHeight;
    ptIqInput->nAvgBlkX = 16;
    ptIqInput->nAvgBlkY = 16;
    ptIqInput->nDegree = 0;
    ptIqInput->tAvgs = ptStats ? ptStats->pAE0 : NULL;
    ptIqInput->pHdrStats = NULL;
    ptIqInput->nMultiLS_CaliCCMUpdate = pAwb->tAwbOutput.nMultiLS_CaliCCMUpdate;
    for (i = 0; i < 9; i++)
        ptIqInput->nMultiLS_CaliCCM[i] = pAwb->tAwbOutput.nMultiLS_CaliCCM[i];

    if (IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId))
    {
        ptIqInput->nMode = IQ_MODE_RGBIR;
    }
    else if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ptIqInput->nMode = IQ_MODE_HDR;
    }
    else if (IspMid_IsHdrType((CameraHDRType_e)pChData->tIspAttr.eHdrType))
    {
        ptIqInput->nMode = IQ_MODE_HDR_EMBED;
    }
    else
    {
        ptIqInput->nMode = IQ_MODE_NORMAL;
    }

    ptIqInput->tIQDebug = &pChData->tIq[pChData->ntIq_active_index].tIqDbg;
    ptIqInput->pNE0 = &pChData->IqNE0;
    ptIqInput->pDefog = &pChData->Defog;
    ptIqInput->pHDRDyn = &pChData->IqHDR;

    if (pChData->nCtrlFlag & 0x1)
    {
        DoIq(pIq->hIq, ptIqInput, &pIq->tIqOutput);
    }
}

void CameraIspAlgo_DoIqPerFrame(IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    u32 i;
    AeInfo_t *pAe;
    AwbInfo_t *pAwb;
    IqInfo_t *pIq;
    IqInput_t *ptIqInput;

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    pAe = &pChData->tAe;
    pAwb = &pChData->tAwb;
    pIq = &pChData->tIq[pChData->ntIq_active_index];
    ptIqInput = &g_IspAlgoInput.iq;

    if ((pAwb->tAwbOutput.tGain.nRgain >= 0x2000) || (pAwb->tAwbOutput.tGain.nGrgain >= 0x2000)
        || (pAwb->tAwbOutput.tGain.nGbgain >= 0x2000)
        || (pAwb->tAwbOutput.tGain.nBgain >= 0x2000))
    {
        ISPMID_DBG("[%s] Gain out of range\n", __FUNCTION__);
    }

    memset(&pIq->tIqOutput.tIsp.Shd.wbg, 0, sizeof(pIq->tIqOutput.tIsp.Shd.wbg));
    pIq->tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
    pIq->tIqOutput.tIsp.Shd.wbg.r_gain = pAwb->tAwbOutput.tGain.nRgain;
    pIq->tIqOutput.tIsp.Shd.wbg.gr_gain = pAwb->tAwbOutput.tGain.nGrgain;
    pIq->tIqOutput.tIsp.Shd.wbg.gb_gain = pAwb->tAwbOutput.tGain.nGbgain;
    pIq->tIqOutput.tIsp.Shd.wbg.b_gain = pAwb->tAwbOutput.tGain.nBgain;

    ptIqInput->nSize = sizeof(IqInput_t);
    ptIqInput->nBV = pAe->tAeOutput.i4BVx16384;
    ptIqInput->nGMBlendRatio = pAe->tAeOutput.GMBlendRatio;
    ptIqInput->nFrameCount = pChData->nFrameCount;
    ptIqInput->nTotalGain = (pAe->tAeOutput.SensorGain * pAe->tAeOutput.IspGain + 512) >> 10;
    ptIqInput->nIspGain = pAe->tAeOutput.IspGain;
    ptIqInput->nIspGainHDR = pAe->tAeOutput.IspGainHDR;
    ptIqInput->nChipTemp = ms_get_temp();
    ptIqInput->nSensorTemp = 36;
    ptIqInput->nColorTemp = pAwb->tAwbOutput.nColorTmp;
    ptIqInput->nAwbRx1024 = pAwb->tAwbOutput.tGain.nRgain;
    ptIqInput->nAwbGx1024 = pAwb->tAwbOutput.tGain.nGrgain;
    ptIqInput->nAwbBx1024 = pAwb->tAwbOutput.tGain.nBgain;
    ptIqInput->nWdrRatiox1024 = 1024;
    ptIqInput->nIrindex = 0;
    ptIqInput->nCropSizeW = pChData->tIspAttr.u16IQWidth;
    ptIqInput->nCropSizeH = pChData->tIspAttr.u16IQHeight;
    ptIqInput->nAvgBlkX = 16;
    ptIqInput->nAvgBlkY = 16;
    ptIqInput->nDegree = 0;
    ptIqInput->tAvgs = ptStats ? ptStats->pAE0 : NULL;
    ptIqInput->pHdrStats = NULL;
    ptIqInput->nMultiLS_CaliCCMUpdate = pAwb->tAwbOutput.nMultiLS_CaliCCMUpdate;
    for (i = 0; i < 9; i++)
        ptIqInput->nMultiLS_CaliCCM[i] = pAwb->tAwbOutput.nMultiLS_CaliCCM[i];

    if (IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId))
    {
        ptIqInput->nMode = IQ_MODE_RGBIR;
    }
    else if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ptIqInput->nMode = IQ_MODE_HDR;
    }
    else if (IspMid_IsHdrType((CameraHDRType_e)pChData->tIspAttr.eHdrType))
    {
        ptIqInput->nMode = IQ_MODE_HDR_EMBED;
    }
    else
    {
        ptIqInput->nMode = IQ_MODE_NORMAL;
    }

    ptIqInput->tIQDebug = &pChData->tIq[pChData->ntIq_active_index].tIqDbg;
    ptIqInput->pNE0 = &pChData->IqNE0;
    ptIqInput->pDefog = &pChData->Defog;
    ptIqInput->pHDRDyn = &pChData->IqHDR;

    if (pChData->nCtrlFlag & 0x1)
    {
        DoIqPerFrame(pIq->hIq, ptIqInput, &pIq->tIqOutput);
    }
}

void CameraIspAlgo_RefreshIqGainData(IspMidChData_t *pChData)
{
    AeInfo_t *pAe = &pChData->tAe;
    IqInfo_t *pIq;

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    pIq = &pChData->tIq[pChData->ntIq_active_index];

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = pAe->tAeOutput.IspGainHDR;
        pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = pAe->tAeOutput.IspGain;
    }
    else
    {
        pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = pAe->tAeOutput.IspGain;
        pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = 1024;
    }

    pIq->tIqOutput.tIsp.Shd.isp_gain_post = 1024;
}

int CameraTimeDiff(CameraTimeInfo_t *ptStart, CameraTimeInfo_t *ptEnd, CamOsTimeDiffUnit_e eUnit)
{
    if (ptStart && ptEnd)
    {
        ptEnd->nTimeCur = CameraGetCurTime(eUnit);
        if (ptEnd->nTimeCur < ptStart->nTimeCur)
            ptEnd->nTimeDiffCur = (ptEnd->nTimeDiffCur - 1) - ptStart->nTimeCur;
        else
            ptEnd->nTimeDiffCur = ptEnd->nTimeCur - ptStart->nTimeCur;

        if (ptEnd->nTimeDiffCur < ptEnd->nTimeDiffMin)
            ptEnd->nTimeDiffMin = ptEnd->nTimeDiffCur;
        if (ptEnd->nTimeDiffCur > ptEnd->nTimeDiffMax)
            ptEnd->nTimeDiffMax = ptEnd->nTimeDiffCur;

        if (ptEnd->nTimeDiffCount)
            ptEnd->nTimeDiffAvg = ((u64)ptEnd->nTimeDiffCur + ptEnd->nTimeDiffAvg * ptEnd->nTimeDiffCount) / (ptEnd->nTimeDiffCount + 1);
        else
            ptEnd->nTimeDiffAvg = ptEnd->nTimeDiffCur;

        ptEnd->nTimeDiffCount++;
        return 0;
    }

    return -1;
}

void CameraIspAlgo_UpdateIQ(IspMidChData_t *pChData, IspAllStats_t *ptStats, u32 u32FrameNum)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u32 u32CurrentFrameCnt;

    if (!pChData || !pChData->bChEnabled || !ptStats)
    {
        ISPMID_ERR("%s, ch data:%p\n", __FUNCTION__, pChData);
        return;
    }

    if (!hIsp)
    {
        ISPMID_ERR("%s, NULL handle\n", __FUNCTION__);
        return;
    }

    if (pChData->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames <= u32FrameNum)
    {
        pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAwb = 4;
    }

    u32CurrentFrameCnt = u32FrameNum % pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal;

    if (IspMid_IsFrameMode(pChData->eRunningMode) == 1)
    {
        if ((1 << u32CurrentFrameCnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoIq)
        {
            CameraSwitchToNextIqIndex(pChData);
            CameraISP_UpdateIqTable(pChData, E_CAMERA_UPDATE_IQTBL_ISP | E_CAMERA_UPDATE_IQTBL_SCL | E_CAMERA_UPDATE_IQTBL_MLOAD);
        }
        CameraSwitchToNextIqPerFrameIndex(pChData);
    }

    if ((1 << u32CurrentFrameCnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe)
    {
        CameraIspAlgo_DoAe(hIsp, pChData, ptStats);
    }

    if ((1 << u32CurrentFrameCnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAwb)
    {
        CameraIspAlgo_DoAwb(pChData, ptStats);
    }

    CameraIspAlgo_RefreshIqGainData(pChData);

    if ((1 << u32CurrentFrameCnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoIq)
    {
        CameraIspAlgo_DoIq(pChData, ptStats);
        CameraISP_UpdateIqDirtyShd(pChData);
    }

    CameraIspAlgo_DoIqPerFrame(pChData, ptStats);
    CameraISP_UpdateIqShdPerFrame(pChData);

    {
        AwbInfo_t *pAwb = &pChData->tAwb;

        pChData->tDbgInfo.nAwbR = pAwb->tAwbOutput.tGain.nRgain;
        pChData->tDbgInfo.nAwbGR = pAwb->tAwbOutput.tGain.nGrgain;
        pChData->tDbgInfo.nAwbGB = pAwb->tAwbOutput.tGain.nGbgain;
        pChData->tDbgInfo.nAwbB = pAwb->tAwbOutput.tGain.nBgain;
    }

    {
        AeInfo_t *pAe = &pChData->tAe;
        AwbInfo_t *pAwb = &pChData->tAwb;
        u8 u8CurIndex = u32FrameNum % 6;

        pChData->tDbgInfo.VpeCmdQFenceID = _IspMid_GetVpeCmdqFenceId();
        pChData->tDbgInfo.nLastFrameIndex = u8CurIndex;
        pChData->tDbgInfo.Shutter[u8CurIndex] = pAe->tAeOutput.Shutter;
        pChData->tDbgInfo.SensorGain[u8CurIndex] = pAe->tAeOutput.SensorGain;
        pChData->tDbgInfo.ColorTmp[u8CurIndex] = pAwb->tAwbOutput.nColorTmp;
    }

    CameraIsp_SaveFrameMetaDataInfoToPool(pChData);
}

void CameraIsp_SensorShutterGainCompensation(u32 nVifCh, IspMidChData_t *pChData)
{
    AeInfo_t *pAe = &pChData->tAe;
    u32 nAcutalSensorGain = pAe->tAeOutput.SensorGain;
    u32 nAcutalSensorGainHDR = pAe->tAeOutput.SensorGainHDR;
    u32 nAcutalShutter = pAe->tAeOutput.Shutter;
    u32 nAcutalShutterHDR = pAe->tAeOutput.ShutterHDR;
    u32 nAcutalIspGain = pAe->tAeOutput.IspGain;
    u32 nAcutalIspGainHDR = pAe->tAeOutput.IspGainHDR;

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        nAcutalSensorGainHDR = DrvSensorTryGain(nVifCh, pAe->tAeOutput.SensorGainHDR);
        nAcutalShutterHDR = DrvSensorTryShutter(nVifCh, pAe->tAeOutput.ShutterHDR);

        nAcutalSensorGain = DrvSensorTryGain(nVifCh + CameraIsp_GetVifHdrChOffset(), pAe->tAeOutput.SensorGain);
        nAcutalShutter = DrvSensorTryShutter(nVifCh + CameraIsp_GetVifHdrChOffset(), pAe->tAeOutput.Shutter);
    }
    else
    {
        nAcutalSensorGain = DrvSensorTryGain(nVifCh, pAe->tAeOutput.SensorGain);
        nAcutalShutter = DrvSensorTryShutter(nVifCh, pAe->tAeOutput.Shutter);
    }

    if ((pAe->tAeOutput.SensorGainHDR != nAcutalSensorGainHDR) || (nAcutalShutterHDR != pAe->tAeOutput.ShutterHDR))
    {
        nAcutalIspGainHDR = nAcutalIspGainHDR * pAe->tAeOutput.SensorGainHDR / nAcutalSensorGainHDR * pAe->tAeOutput.ShutterHDR / nAcutalShutterHDR;
    }

    if ((pAe->tAeOutput.SensorGain != nAcutalSensorGain) || (nAcutalShutter != pAe->tAeOutput.Shutter))
    {
        nAcutalIspGain = nAcutalIspGain * pAe->tAeOutput.SensorGain / nAcutalSensorGain * pAe->tAeOutput.Shutter / nAcutalShutter;
    }

    pAe->tAeOutput.SensorGain = nAcutalSensorGain;
    pAe->tAeOutput.SensorGainHDR = nAcutalSensorGainHDR;
    pAe->tAeOutput.Shutter = nAcutalShutter;
    pAe->tAeOutput.ShutterHDR = nAcutalShutterHDR;
    pAe->tAeOutput.IspGain = (nAcutalIspGain < 1024) ? 1024 : nAcutalIspGain;
    pAe->tAeOutput.IspGainHDR = (nAcutalIspGainHDR < 1024) ? 1024 : nAcutalIspGainHDR;
}

void IspMidWqApplyIqShadow(void *pParam)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;

    _CameraIsp_ApplyIQ(&g_tIspMidHandler, ptParam->IspShadowTypeParam_t.uCH, ptParam->IspShadowTypeParam_t.isp_shadow_type, ptParam->IspShadowTypeParam_t.utIq_index, ptParam->IspShadowTypeParam_t.utIqPerFrame_index);
}

IspMidWorkResult_e CameraIsp_AddIqShadowWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, CameraIqGroup_e eCameraShadowGroup)
{
    IspMidWorkParam_t tIspMidWorkParam;
    IspMidWorkResult_e eResult = ISPMID_WORK_OK;
    u32 nForceRun = IspMid_IsFrameMode((CameraMode_e)pChData->tIspAttr.eMode);

    tIspMidWorkParam.IspShadowTypeParam_t.uCH = nSerialCh;
    tIspMidWorkParam.IspShadowTypeParam_t.isp_shadow_type = eCameraShadowGroup;

    tIspMidWorkParam.IspShadowTypeParam_t.utIq_index = pChData->ntIq_active_index;
    tIspMidWorkParam.IspShadowTypeParam_t.utIqPerFrame_index = pChData->ntIqPerFrame_active_index;

    if (eCameraShadowGroup == eCameraIqGroup0_FS)
    {
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG0FS", nForceRun);
    }
    else if (eCameraShadowGroup == eCameraIqGroup0_FE)
    {
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG0FE", nForceRun);
    }
    else if (eCameraShadowGroup == eCameraIqGroup1_FS)
    {
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG1FS", nForceRun);
    }
    else if (eCameraShadowGroup == eCameraIqGroup1_FE)
    {
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG1FE", nForceRun);
    }

    return eResult;
}

void IspMidWqApplyDGain(void *pParam)
{
    IspMidWorkParam_t *pWorkParam = (IspMidWorkParam_t *)pParam;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData;
    u32 *pGain;
    u32 u32gain_p0_pre = 0;
    u32 u32gain_p0;
    u32 u32gain_p1;
    u32 u32gain_post;

    if (!hIsp)
        return;

    pChData = g_tIspMidHandler.pChData[pWorkParam->IspParam_t.uCH];
    if (!pChData || !pChData->bChEnabled)
        return;

    pGain = (u32 *)(pWorkParam->IspParam_t.data + sizeof(IQ_WBG_CFG));
    u32gain_p0 = pGain[0];
    u32gain_p1 = pGain[1];
    u32gain_post = pGain[2];
    if (!IspMid_IsPost3DNR(pChData->eRunningMode, pChData->tIspAttr.eHdrType))
    {
        u32gain_p0_pre = u32gain_p0;
        u32gain_p0 = 0;
    }
    pWorkParam->IspParam_t.data[40] = IspMid_IsEnableHdrPipe(pChData->eRunningMode);

    DrvIsp_ApplyDGain(hIsp, (IQ_WBG_CFG *)pWorkParam->IspParam_t.data, u32gain_p0_pre, u32gain_p0, u32gain_p1, u32gain_post);
}

static void IspMidWqApplyDGainBypassMode(void *pParam)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    IQ_WBG_CFG tWbg;

    handle = DrvIsp_GetHandle();
    if (handle == (ISP_DRV_HANDLE)0x0)
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("%s, NULL handle!\n","IspMidWqApplyDGainBypassMode");
        }
    }
    else
    {
        memset(&tWbg,0,0x2c);
        DrvIsp_ApplyDGain(handle,&tWbg,0,0,0,0);
    }
}

void IspWqIspApplyAeOutputParam(void *pParam)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;
    IspMidChData_t *pChData;
    AeInfo_t *pAe;

    if (ptParam->AeOutputParam_t.uCH >= 4)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 3965);
        return;
    }

    pChData = g_tIspMidHandler.pChData[ptParam->AeOutputParam_t.uCH];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 3972);
        return;
    }

    pAe = &pChData->tAe;
    pAe->tAeOutput.Shutter = ptParam->AeOutputParam_t.Shutter;
    pAe->tAeOutput.SensorGain = ptParam->AeOutputParam_t.SensorGain;
    pAe->tAeOutput.IspGain = ptParam->AeOutputParam_t.IspGain;
    pAe->tAeOutput.ShutterHDR = ptParam->AeOutputParam_t.ShutterHDR;
    pAe->tAeOutput.SensorGainHDR = ptParam->AeOutputParam_t.SensorGainHDR;
    pAe->tAeOutput.IspGainHDR = ptParam->AeOutputParam_t.IspGainHDR;
    pAe->tAeOutput.CurYx10 = ptParam->AeOutputParam_t.CurYx10;
    pAe->tAeOutput.AvgYx10 = ptParam->AeOutputParam_t.AvgYx10;
    pAe->tAeOutput.FNx10 = ptParam->AeOutputParam_t.FNx10;
    pAe->tAeOutput.DebandFPS = ptParam->AeOutputParam_t.DebandFPS;
}

IspMidWorkResult_e CameraIsp_AddDGainWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff)
{
    IqInfo_t *pIq;
    IspMidWorkParam_t tIspMidWorkParam;
    void *pTempAddr;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nSerialCh);
        return ISPMID_WORK_FAIL;
    }

    if (pChData->IqNE0.dummy2 == 0xDB)
        return ISPMID_WORK_OK;

    pIq = &pChData->tIq[pChData->ntIq_active_index];

    tIspMidWorkParam.IspParam_t.uCH = nSerialCh;
    pTempAddr = tIspMidWorkParam.IspParam_t.data;

    memcpy(pTempAddr, &pIq->tIqOutput.tIsp.Shd.wbg, sizeof(IQ_WBG_CFG));
    pTempAddr += sizeof(IQ_WBG_CFG);

    *(u32 *)pTempAddr = pIq->tIqOutput.tIsp.Shd.isp_gain_p0;
    pTempAddr += sizeof(u32);

    *(u32 *)pTempAddr = pIq->tIqOutput.tIsp.Shd.isp_gain_p1;
    pTempAddr += sizeof(u32);

    *(u32 *)pTempAddr = pIq->tIqOutput.tIsp.Shd.isp_gain_post;

    return IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Dgain_Frm_Cnt_Diff, IspMidWqApplyDGain, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "DGain", IspMid_IsFrameMode(pChData->tIspAttr.eMode));
}

void CameraISP_AddDGainBypassModeWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff)
{
    IspMidWorkParam_t tIspMidWorkParam;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%u data:%p\n", __FUNCTION__, nSerialCh, pChData);
        return;
    }

    tIspMidWorkParam.IspParam_t.uCH = nSerialCh;
    memset(tIspMidWorkParam.IspParam_t.data, 0, sizeof(tIspMidWorkParam.IspParam_t.data));

    IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Dgain_Frm_Cnt_Diff, IspMidWqApplyDGainBypassMode, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "DGainByp", IspMid_IsFrameMode(pChData->tIspAttr.eMode));
}

void IspMidWqSetSensorShutter(void *pParam)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;

    if (!(g_nIspSkipFuncFlag & 0x1))
    {
        DrvSensorSetUs(ptParam->SensorParam_t.uCH, ptParam->SensorParam_t.uShutter);
    }
}

void IspMidWqSetSensorGain(void *pParam)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;

    if (!(g_nIspSkipFuncFlag & 0x1))
    {
        DrvSensorSetGain(ptParam->SensorParam_t.uCH, ptParam->SensorParam_t.uGain);
    }
}

IspMidWorkResult_e CameraIsp_AddSensorShutterGainWorkQueue(u32 nVifCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff)
{
    u32 nResult = 0;
    AeInfo_t *pAe;
    IspMidWorkParam_t tIspMidWorkParam;
    char stShutter[10] = "Shutter";
    char stGain[10] = "Gain";
    u32 nForceRun;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nVifCh);
        return ISPMID_WORK_FAIL;
    }

    nForceRun = IspMid_IsFrameMode(pChData->tIspAttr.eMode);
    pAe = &pChData->tAe;

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        tIspMidWorkParam.SensorParam_t.uCH = nVifCh;
        tIspMidWorkParam.SensorParam_t.uGain = pAe->tAeOutput.SensorGainHDR;
        tIspMidWorkParam.SensorParam_t.uShutter = pAe->tAeOutput.ShutterHDR;
        nResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Shutter_Frm_Cnt_Diff, IspMidWqSetSensorShutter, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, "ShutterS", nForceRun);
        nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Gain_Frm_Cnt_Diff, IspMidWqSetSensorGain, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, "GainS", nForceRun);

        nVifCh += DrvIsp_Vif_GetHdrChOffset();
        strcpy(stShutter, "ShutterL");
        strcpy(stGain, "GainL");
    }

    tIspMidWorkParam.SensorParam_t.uCH = nVifCh;
    tIspMidWorkParam.SensorParam_t.uGain = pAe->tAeOutput.SensorGain;
    tIspMidWorkParam.SensorParam_t.uShutter = pAe->tAeOutput.Shutter;

    nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Shutter_Frm_Cnt_Diff, IspMidWqSetSensorShutter, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, stShutter, nForceRun);
    nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Gain_Frm_Cnt_Diff, IspMidWqSetSensorGain, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, stGain, nForceRun);

    return nResult ? ISPMID_WORK_FAIL : ISPMID_WORK_OK;
}

void CameraISP_AddAeOutputParamWorkQueue(u32 nChSerialNum, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff)
{
    IspMidWorkParam_t tIspMidWorkParam;
    AeInfo_t *pAe;

    if (nChSerialNum >= 4)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 4136);
        return;
    }

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 4142);
        return;
    }

    pAe = &pChData->tAe;

    tIspMidWorkParam.AeOutputParam_t.uCH = nChSerialNum;
    tIspMidWorkParam.AeOutputParam_t.Shutter = pAe->tAeOutput.Shutter;
    tIspMidWorkParam.AeOutputParam_t.SensorGain = pAe->tAeOutput.SensorGain;
    tIspMidWorkParam.AeOutputParam_t.IspGain = pAe->tAeOutput.IspGain;
    tIspMidWorkParam.AeOutputParam_t.ShutterHDR = pAe->tAeOutput.ShutterHDR;
    tIspMidWorkParam.AeOutputParam_t.SensorGainHDR = pAe->tAeOutput.SensorGainHDR;
    tIspMidWorkParam.AeOutputParam_t.IspGainHDR = pAe->tAeOutput.IspGainHDR;
    tIspMidWorkParam.AeOutputParam_t.CurYx10 = pAe->tAeOutput.CurYx10;
    tIspMidWorkParam.AeOutputParam_t.AvgYx10 = pAe->tAeOutput.AvgYx10;
    tIspMidWorkParam.AeOutputParam_t.FNx10 = pAe->tAeOutput.FNx10;
    tIspMidWorkParam.AeOutputParam_t.DebandFPS = pAe->tAeOutput.DebandFPS;

    IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspAeOutputParamFrameDiff, IspWqIspApplyAeOutputParam, ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, &tIspMidWorkParam, "AeOutParam", IspMid_IsFrameMode((CameraMode_e)pChData->tIspAttr.eMode));
}

void CameraIsp_SensorAeNotify(u32 nVifCh, IspMidChData_t *pChData, SensorNotifyType_e eNofityFrameType)
{
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nVifCh);
        return;
    }

    if (g_nIspSkipFuncFlag & 0x1)
        return;

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode) && nVifCh == 0)
    {
        DrvSensorAeNotify(nVifCh, eNofityFrameType);

        nVifCh += CameraIsp_GetVifHdrChOffset();
    }

    DrvSensorAeNotify(nVifCh, eNofityFrameType);
}

void CameraIspAlgo_AWB_SwitchSourceHdrPipe(u32 nSerialCh, IspMidChData_t *pChData)
{
    MS_BOOL bAWB_En = 0, bLongFrame;
    ISP_AWB_SOURCE_SELECT eIsp_AWB_Source;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u32 nSensorCurrentFrame;

    if (!pChData || !pChData->bChEnabled || !hIsp)
        return;

    if (!IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        return;

    nSensorCurrentFrame = DrvIsp_GetSensorFrameCount();

    if (pChData->nSensorLastFrame >= nSensorCurrentFrame)
    {
        pChData->nSensorLastFrame = nSensorCurrentFrame;
        return;
    }

    pChData->nSensorLastFrame = nSensorCurrentFrame;

    DrvIsp_AWB_GetStatsEnable(hIsp, &bAWB_En);

    if (bAWB_En)
    {
        DrvIsp_AWB_StatsEnable(hIsp, 0);
    }
    else
    {
        if (pChData->bNextFrameEnable == 1)
        {
            DrvIsp_AWB_StatsEnable(hIsp, 1);
        }
        else
        {
            DrvIsp_AWB_GetSourceSelect(hIsp, &eIsp_AWB_Source);
            eIsp_AWB_Source = (eIsp_AWB_Source == AWB_SOURCE_P0_OBC_BF_HDR) ? AWB_SOURCE_P1_OBC_BF_HDR : AWB_SOURCE_P0_OBC_BF_HDR;

            DrvIsp_AWB_StatisticConfigHDR(hIsp, &pChData->tIspAttr, eIsp_AWB_Source);
            bLongFrame = (eIsp_AWB_Source == AWB_SOURCE_P1_OBC_BF_HDR) ? 1 : 0;
            DrvIsp_AWB_SwitchHwBuffForHdrPipe(hIsp, bLongFrame);
        }

        pChData->bNextFrameEnable = (pChData->bNextFrameEnable + 1) & 0x1;
    }
}

static void SensorFrameDoneProc(void *pData, void *pParam)
{
    IspMidHandle_t *ptIspMidHandler = (IspMidHandle_t *)pData;
    u32 nSensorId = (u32)pParam & 0xFFFF;
    u32 bShortFrame = (u32)pParam & 0x10000;
    IspMidChData_t *pChData;
    unsigned int n;
    u32 nFrmCh;
    u8 nVifCh;
    u8 bLef;

    CamOsMutexLock(&ptIspMidHandler->tGlobalLock);

    for (n = 0; n < 4; n++)
    {
        pChData = ptIspMidHandler->pChData[n];
        if (!pChData || !pChData->bChEnabled || (pChData->nSensorID != nSensorId))
            continue;

        if (IspMid_IsHdrDivideMode(pChData))
        {
            bLef = IspMid_IsHdrLefFrame(pChData);
            if (bShortFrame)
            {
                if (bLef == 0)
                    continue;
            }
            else if (bLef == 1)
            {
                continue;
            }
        }

        nVifCh = CameraIsp_GetVifChBySensorId(pChData);
        if (pChData->nCtrlFlag & 0x10)
        {
            nFrmCh = nVifCh;
            if (IspMid_IsHdrDivideMode(pChData) && IspMid_IsHdrLefFrame(pChData) == 1 && DrvIsp_Vif_GetHdrChOffset() == nVifCh)
                nFrmCh = nVifCh - DrvIsp_Vif_GetHdrChOffset();
            pChData->nCurSensorFID = DrvVif_GetSensorFrmCnt64(nFrmCh);
            IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nCurSensorFID, ISPMID_WORK_PARAM_TYPE_SENSOR, 1);
            if (IspMid_IsHdrDivideMode(pChData))
            {
                if (IspMid_IsHdrLefFrame(pChData) == 0 && nVifCh == 0)
                {
                    CameraIsp_SensorAeNotify(nVifCh, pChData, SENSOR_FRAME_ACTIVE);
                    CameraIsp_SensorAeNotify(DrvIsp_Vif_GetHdrChOffset() + nVifCh, pChData, SENSOR_FRAME_ACTIVE);
                }
            }
            else
            {
                CameraIsp_SensorAeNotify(nVifCh, pChData, SENSOR_FRAME_ACTIVE);
            }
        }
        break;
    }

    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);
}

static void SensorFrameDoneISR(void *pData)
{
    IspMidHandle_t *ptIspMidHandler = &g_tIspMidHandler;
    IspMidChData_t *pChData = NULL;
    u32 nVifCh = ((u32)pData & 0x3F) * 4;
    u32 nSensorId = 0;
    u8 nPlaneID;
    int n;

    DrvVif_GetDev2SNRPadID(DrvVif_ChnID2DevID(nVifCh), (u8 *)&nSensorId, &nPlaneID);

    for (n = 0; n < 4; n++)
    {
        pChData = ptIspMidHandler->pChData[n];
        if (pChData && pChData->nSensorID == nSensorId)
            break;
    }
    if (n == 4)
        return;

    if (!pChData->bChEnabled)
        return;
    if (!IspMid_IsFrameMode(pChData->tIspAttr.eMode))
        return;
    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode) && nVifCh == DrvIsp_Vif_GetHdrChOffset())
        return;
    if (IspMid_IsHdrDivideMode(pChData) && nVifCh == DrvIsp_Vif_GetHdrChOffset())
        nSensorId |= 0x10000;

    if (IspMidThreadWqAdd(&ptIspMidHandler->tSensorWorkQ, SensorFrameDoneProc, ptIspMidHandler, (void *)nSensorId) < 0)
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 4400);
}

int CameraIspAlgo_Do3ASyncStats(IspProcFrameStatsInfo *ptFrameStatsInfo)
{
    u32 uVar1;
    char *pcVar2;
    u32 a;
    u32 *puVar3;
    IspProcFrameStatsInfo *pIVar4;
    int iVar5;
    int iVar6;
    u32 b;
    u8 *puVar7;
    void *pvVar8;
    u8 *puVar9;
    void *pvVar10;
    void *pvVar11;
    u8 *puVar12;
    u64 uVar13;
    u8 *pAE0[4];
    u8 *pAWB[4];
    u8 *pHisto0[4];

    b = ptFrameStatsInfo->u32ChSyncNum;
    iVar5 = 0;
    uVar1 = 0;
    puVar3 = ptFrameStatsInfo->u32StatsBufReady;
    pIVar4 = ptFrameStatsInfo;
    do
    {
        if (*puVar3 == 1)
        {
            puVar12 = pIVar4->tStatisticsBuf[0].pAE0;
            puVar7 = pIVar4->tStatisticsBuf[0].pAWB;
            puVar9 = pIVar4->tStatisticsBuf[0].pHisto0;
            pAE0[uVar1] = puVar12;
            pAWB[uVar1] = puVar7;
            pHisto0[uVar1] = puVar9;
            if (((puVar12 == NULL) || (puVar9 == NULL)) || (puVar7 == NULL))
            {
                iVar5 = -5;
            }
            else if (pIVar4->tStatisticsBuf[0].pAWB_short_frame == NULL)
            {
                iVar5 = -5;
            }
            uVar1 = uVar1 + 1;
        }
        pIVar4 = (IspProcFrameStatsInfo *)&pIVar4->tStatisticsBuf[0].pRGBIR;
        puVar3 = puVar3 + 1;
    } while (pIVar4 != (IspProcFrameStatsInfo *)&ptFrameStatsInfo->tStatisticsBuf[3].pRGBIR);
    pvVar11 = (ptFrameStatsInfo->tStatsResult).pAE0;
    pvVar8 = (ptFrameStatsInfo->tStatsResult).pAWB;
    pvVar10 = (ptFrameStatsInfo->tStatsResult).pHisto0;
    if (((pvVar11 == NULL) || (pvVar10 == NULL)) || (pvVar8 == NULL))
    {
        iVar5 = -4;
    }
    else if ((ptFrameStatsInfo->tStatsResult).pAWB_short_frame == NULL)
    {
        iVar5 = -4;
    }
    if (uVar1 != b)
    {
        iVar5 = -3;
    }
    if (uVar1 == 0)
    {
        if (b != 0)
        {
            uVar1 = IspLogGetEn();
            if (!(uVar1 & 0x1))
            {
                return -1;
            }
            pcVar2 = "[%s] StatsBufReady is not ready\n";
            goto LAB_0003d8d6;
        }
LAB_0003d8c4:
        uVar1 = IspLogGetEn();
        if (!(uVar1 & 0x1))
        {
            return -1;
        }
        pcVar2 = "[%s] ChSyncNum is 0\n";
        goto LAB_0003d8d6;
    }
    if (b == 0) goto LAB_0003d8c4;
    if (iVar5 == 0)
    {
        iVar5 = 0;
        do
        {
            a = 0;
            for (uVar1 = a; (int)uVar1 < (int)b; uVar1 = uVar1 + 1)
            {
                a = a + pAE0[uVar1][iVar5];
            }
            uVar1 = ((u32)(a) / (u32)(b));
            *(s8 *)((int)pvVar11 + iVar5) = (s8)uVar1;
            iVar5 = iVar5 + 1;
        } while (iVar5 != 0x1000);
        iVar5 = 0;
        do
        {
            uVar1 = 0;
            for (iVar6 = 0; iVar6 < (int)b; iVar6 = iVar6 + 1)
            {
                uVar1 = uVar1 + pHisto0[iVar6][iVar5];
            }
            uVar1 = ((u32)(uVar1) / (u32)(b));
            *(s8 *)((int)pvVar10 + iVar5) = (s8)uVar1;
            iVar5 = iVar5 + 1;
        } while (iVar5 != 0x100);
        iVar5 = 0;
        do
        {
            uVar13 = (((u64)(u32)((int)(iVar5) % (int)(b)) << 32) | (u32)((int)(iVar5) / (int)(b)));
            iVar6 = iVar5 * 0x180;
            iVar5 = iVar5 + 1;
            memcpy((void *)((int)pvVar8 + iVar6),pAWB[(int)(uVar13 >> 0x20)] + iVar6,0x180);
        } while (iVar5 != 0x5a);
        return 0;
    }
    switch(iVar5)
    {
        case -5:
        uVar1 = IspLogGetEn();
        if (!(uVar1 & 0x1))
        {
            return -1;
        }
        pcVar2 = "[%s] Source Data is NULL pointer\n";
        break;
        case -4:
        uVar1 = IspLogGetEn();
        if (!(uVar1 & 0x1))
        {
            return -1;
        }
        pcVar2 = "[%s] Result Data is NULL pointer\n";
        break;
        case -3:
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x1)
        {
            CamOsPrintf("[%s] StatsBufReady count and ChSyncNum is mismatched (%d, %d)\n", "CameraIspAlgo_Do3ASyncStats",0xfffffffd,ptFrameStatsInfo->u32ChSyncNum);
        }
        default:
        goto LAB_0003d998;
    }
LAB_0003d8d6:
    CamOsPrintf(pcVar2,"CameraIspAlgo_Do3ASyncStats");
LAB_0003d998:
    return -1;
}

u64 CameraIspAlgo_AlignNextSensorFID(IspMidChData_t *pChData, u32 u32NextIqFrmCntDiff)
{
    u64 u64NextSensorFID;

    u64NextSensorFID = pChData->nCurSensorFID + 1;

    return u64NextSensorFID;
}

int CameraIspAlgo_IQProcFrame(u32 nCh, IspMidChData_t *pChData, MS_BOOL bCus3AProcFlag, u8 u8Sync3aMode)
{
    bool bVar1;
    u8 uVar2;
    IspMidWorkResult_e IVar3;
    u32 uVar4;
    u32 uVar5;
    u32 u32Gain_Frm_Cnt_Diff;
    u32 uVar6;
    u32 uVar7;
    int iVar8;
    int iVar9;
    u32 nVifCh;
    u64 uVar10;
    u64 uVar11;
    u32 uVar12;

    uVar4 = (u32)pChData->nFrameCount;
    uVar10 = (((u64)((u32)(uVar4) % (u32)((pChData->tIsp_3A_FrameCnt).nISP3AFramePeriodTotal)) << 32) | ((u32)(uVar4) / (u32)((pChData->tIsp_3A_FrameCnt).nISP3AFramePeriodTotal)));
    uVar5 = (u32)(uVar10 >> 0x20);
    if (pChData->nCtrlFlag & 0x31)
    {
        CameraIspAlgo_UpdateIQ(pChData,&pChData->tRefStatisticsBuf,uVar4);
    }
    if (pChData->nSensorID < 4)
    {
        uVar4 = CameraIsp_GetVifChBySensorId(pChData);
        nVifCh = uVar4 & 0xff;
        uVar2 = IspMid_IsHdrDivideMode(pChData);
        uVar7 = nVifCh;
        if (((uVar2 != 0) && (uVar2 = IspMid_IsHdrLefFrame(pChData), uVar2 == 1)) && (uVar4 = DrvIsp_Vif_GetHdrChOffset(), uVar4 == nVifCh))
        {
            uVar4 = DrvIsp_Vif_GetHdrChOffset();
            uVar7 = nVifCh - uVar4;
        }
        uVar11 = DrvVif_GetSensorFrmCnt64(uVar7);
        pChData->nCurSensorFID = uVar11;
        uVar4 = (pChData->tSrInfo).nAEGainDelay;
        uVar6 = (pChData->tSrInfo).nAEShutterDelay;
        if (uVar4 < uVar6)
        {
            uVar4 = uVar6;
        }
        uVar6 = (u32)pChData->nCurSensorFID;
        iVar8 = *(int *)((int)&pChData->nCurSensorFID + 4);
        uVar7 = uVar4 + 1;
        iVar9 = uVar6 + 1;
        *(u32 *)&pChData->nLast3ASensorFID = uVar6;
        *(int *)((int)&pChData->nLast3ASensorFID + 4) = iVar8;
        iVar8 = iVar8 + (u32)(0xfffffffe < uVar6);
        bVar1 = true;
    }
    else
    {
        iVar9 = (int)pChData->nFrameCount;
        iVar8 = *(int *)((int)&pChData->nFrameCount + 4);
        uVar7 = 1;
        *(u32 *)&pChData->nCurSensorFID = 0;
        *(u32 *)((int)&pChData->nCurSensorFID + 4) = 0;
        *(u32 *)&pChData->nLast3ASensorFID = 0;
        *(u32 *)((int)&pChData->nLast3ASensorFID + 4) = 0;
        bVar1 = false;
        nVifCh = 0;
    }
    if ((((bCus3AProcFlag != 0) || ((1 << (uVar5 & 0xff) & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAe) != 0)) && (((pChData->nCtrlFlag & 0x10) != 0 || (u8Sync3aMode != 0)))) && (((pChData->tAe).tAeOutput.Change != 0 && (bVar1))))
    {
        u32Gain_Frm_Cnt_Diff = (pChData->tIsp_3A_FrameCnt).uGainFrmCntDiff;
        IVar3 = CameraIsp_AddSensorShutterGainWorkQueue (nVifCh,pChData,(((u64)(u32)(iVar8) << 32) | (u32)(iVar9)), (pChData->tIsp_3A_FrameCnt).uShutterFrmCntDiff,u32Gain_Frm_Cnt_Diff);
        if ((IVar3 == ISPMID_WORK_FAIL) && (uVar4 = IspLogGetEn(), (uVar4 & 0x1) != 0))
        {
            CamOsPrintf("[%d]Add ShutterGain WQ fail, Add[%lld + %d], Execute[%lld]\n",nCh,((u64)(u32)iVar8 << 32) | (u32)iVar9, (pChData->tIsp_3A_FrameCnt).uShutterFrmCntDiff, pChData->nCurSensorFID);
        }
    }
    if (((pChData->nCtrlFlag & 0x1) != 0) && ((pChData->IqNE0).dummy2 != 0xdb))
    {
        IVar3 = CameraIsp_AddDGainWorkQueue(nCh,pChData,(((u64)(u32)(iVar8) << 32) | (u32)(iVar9)),uVar7);
        if ((IVar3 == ISPMID_WORK_FAIL) && (uVar4 = IspLogGetEn(), (uVar4 & 0x1) != 0))
        {
            CamOsPrintf("[%d]Add DGain WQ fail, Add[%lld + %d], Execute[%lld]\n",nCh, ((u64)(u32)iVar8 << 32) | (u32)iVar9, uVar7, pChData->u64CtxProcFrameID);
        }
        uVar12 = 0;
        IVar3 = CameraIsp_AddIqShadowWorkQueue (nCh,pChData,(((u64)(u32)(iVar8) << 32) | (u32)(iVar9)),uVar7,eCameraIqGroup0_FS);
        if ((IVar3 == ISPMID_WORK_FAIL) && (uVar4 = IspLogGetEn(), (uVar4 & 0x1) != 0))
        {
            CamOsPrintf("[%d]Add IQG0FS WQ fail, Add[%lld + %d], Execute[%lld]\n",nCh,((u64)(u32)iVar8 << 32) | (u32)iVar9,uVar7, pChData->u64CtxProcFrameID);
        }
        uVar12 = 1;
        IVar3 = CameraIsp_AddIqShadowWorkQueue (nCh,pChData,(((u64)(u32)(iVar8) << 32) | (u32)(iVar9)),uVar7,eCameraIqGroup0_FE);
        if ((IVar3 == ISPMID_WORK_FAIL) && (uVar4 = IspLogGetEn(), (uVar4 & 0x1) != 0))
        {
            CamOsPrintf("[%d]Add IQG0FE WQ fail, Add[%lld + %d], Execute[%lld]\n",nCh,((u64)(u32)iVar8 << 32) | (u32)iVar9,uVar7, pChData->u64CtxProcFrameID);
        }
    }
    if (((bCus3AProcFlag != 0) || ((1 << (uVar5 & 0xff) & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAe) != 0)) && (((pChData->nCtrlFlag & 0x10) != 0 || (u8Sync3aMode != 0))))
    {
        CameraISP_AddAeOutputParamWorkQueue(nCh,pChData,(u64)((u32)pChData->nFrameCount + 1),0);
    }
    return 0;
}

void FrameDoneProcFrameMode(IspMidChData_t *pChData, u32 nParam)
{
    bool bVar1;
    bool bVar2;
    u32 nCh;
    u8 uVar4;
    u16 uVar5;
    ISP_DRV_HANDLE handle;
    u32 uVar6;
    int iVar7;
    u32 uVar8;
    int iVar9;
    IspMidWorkResult_e IVar10;
    void *pvVar11;
    u32 uVar12;
    void *pvVar13;
    u32 uVar14;
    void *pvVar15;
    IspMidChData_t *pIVar16;
    IspAllStats_t *pIVar17;
    IspAllStats_t *pIVar18;
    IspMidChData_t *pChData_00;
    IspMidChData_t **ppIVar19;
    u32 uVar21;
    u32 uVar22;
    IspAllStats_t *pIVar23;
    u32 uVar24;
    bool bVar25;
    u64 uVar26;
    ProcFrameInfo_t tFrameInfo;
    IspMidChData_t **ppIVar20;

    handle = DrvIsp_GetHandle();
    if (handle == (ISP_DRV_HANDLE)0x0)
    {
        uVar6 = IspLogGetEn();
        if (uVar6 & 0x2)
        {
            uVar12 = 0x125e;
LAB_00042f00:
            CamOsPrintf("%s, line:%d\n","FrameDoneProcFrameMode",uVar12);
        }
    }
    else
    {
        uVar6 = g_tIspMidHandler.nFDLastRdmaFenceID & 0xffff;
        g_tIspMidHandler.nFrameDoneProcFrameModeCounter = g_tIspMidHandler.nFrameDoneProcFrameModeCounter + 1;
        uVar5 = DrvIsp_GetRdmaFenceID(handle,ISP_DMA_PIPE0);
        if (0x1f < uVar6 - uVar5)
        {
            bVar2 = false;
            do
            {
                iVar7 = IspFrameCtxtRingBufPop(g_tIspMidHandler.hProcFrameQueue,&tFrameInfo);
                nCh = tFrameInfo.nCh;
                if (iVar7 < 0)
                {
                    return;
                }
                pChData_00 = g_tIspMidHandler.pChData[tFrameInfo.nCh];
                if ((pChData_00 == NULL) || (pChData_00->bChEnabled == 0))
                {
                    uVar6 = IspLogGetEn();
                    if (!(uVar6 & 0x2))
                    {
                        return;
                    }
                    uVar12 = 0x127b;
                    goto LAB_00042f00;
                }
                bVar1 = 3 < pChData_00->nSensorID;
                if (bVar1)
                {
                    uVar24 = 0;
                }
                else
                {
                    uVar6 = CameraIsp_GetVifChBySensorId(pChData_00);
                    uVar24 = uVar6 & 0xff;
                }
                uVar6 = IspLogGetEn();
                if (uVar6 & 0x8)
                {
                    CamOsPrintf("[%s]nCh: %d, nParam: 0x%x\n","FrameDoneProcFrameMode",nCh,nParam);
                }
                if ((((pChData_00->nCtrlFlag & 4) != 0) && ((pChData_00->IqNE0).dummy2 != 0xdb)) && (-1 < tFrameInfo.nMloadBufID))
                {
                    IspMLoadFreeFrame(pChData_00->hMload,tFrameInfo.nMloadBufID);
                }
                uVar26 = CameraGetCurTime(CAM_OS_TIME_DIFF_MS);
                uVar6 = (u32)uVar26;
                pChData_00->u32FrameEndTime = uVar6;
                if (pChData_00->u32CurTime < uVar6)
                {
                    uVar8 = uVar6 - pChData_00->u32CurTime;
                }
                else
                {
                    uVar8 = 0;
                }
                pChData_00->u32SwProcTime = uVar8;
                pChData_00->u32HwProcTime = nParam >> 0x14;
                pChData_00->u32RdmaFenceId = (u32)tFrameInfo.nFenceID;
                *(u32 *)&pChData_00->u64FDProcFrameID = (u32)tFrameInfo.nFrameID;
                *(u32 *)((int)&pChData_00->u64FDProcFrameID + 4) = *(u32 *)((char *)&tFrameInfo.nFrameID + 4);
                g_tIspMidHandler.nFDLastRdmaFenceID = (u32)tFrameInfo.nFenceID;
                if (tFrameInfo.bBypass3AProc == 1)
                {
                    uVar6 = IspLogGetEn();
                    if (uVar6 & 0x8)
                    {
                        CamOsPrintf("[%d] Bypass 3A/IQ process\n",nCh);
                    }
                }
                else
                {
                    uVar6 = (u32)pChData_00->nFrameCount;
                    iVar7 = *(int *)((int)&pChData_00->nFrameCount + 4);
                    *(u32 *)&pChData_00->nFrameCount = uVar6 + 1;
                    *(u32 *)((int)&pChData_00->nFrameCount + 4) = iVar7 + (u32)(0xfffffffe < uVar6);
                    if (tFrameInfo.tStatsBufInfo.pAE0 != NULL)
                    {
                        uVar4 = IspMid_IsSync3AMode(pChData_00);
                        if (uVar4 == 0)
                        {
                            pIVar17 = &tFrameInfo.tStatsBufInfo;
                            pIVar18 = &pChData_00->tRefStatisticsBuf;
                            pChData_00->tRefStatisticsBuf = tFrameInfo.tStatsBufInfo;
                        }
                        else
                        {
                            iVar7 = (u32)pChData_00->nFrameCount % 6;
                            pIVar17 = g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf + nCh;
                            pIVar17->pAE0 = tFrameInfo.tStatsBufInfo.pAE0;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pAE1 = tFrameInfo.tStatsBufInfo.pAE1;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pAWB = tFrameInfo.tStatsBufInfo.pAWB;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pHisto0 = tFrameInfo.tStatsBufInfo.pHisto0;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pHisto1 = tFrameInfo.tStatsBufInfo.pHisto1;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pAF = tFrameInfo.tStatsBufInfo.pAF;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pAWB_short_frame = tFrameInfo.tStatsBufInfo.pAWB_short_frame;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pRGBIR = tFrameInfo.tStatsBufInfo.pRGBIR;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].u32StatsBufReady[nCh] = 1;
                            uVar6 = g_tIspMidHandler.tFrameStatsInfo[iVar7].u32ChSyncNum + 1;
                            g_tIspMidHandler.tFrameStatsInfo[iVar7].u32ChSyncNum = uVar6;
                            if (g_tIspMidHandler.u32GroupNum[pChData_00->eChGroupID - E_CAMERA_GROUP_ID0] <= uVar6 )
                            {
                                pvVar11 = g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pAE1;
                                pvVar13 = g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pAWB;
                                pvVar15 = g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pHisto0;
                                pIVar18 = &g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatsResult;
                                pIVar18->pAE0 = pIVar17->pAE0;
                                g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatsResult.pAE1 = pvVar11;
                                g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatsResult.pAWB = pvVar13;
                                g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatsResult.pHisto0 = pvVar15;
                                pvVar11 = g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pAF;
                                pvVar13 = g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh]. pAWB_short_frame;
                                pvVar15 = g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pRGBIR;
                                g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatsResult.pHisto1 = g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatisticsBuf[nCh].pHisto1;
                                g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatsResult.pAF = pvVar11;
                                g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatsResult.pAWB_short_frame = pvVar13;
                                g_tIspMidHandler.tFrameStatsInfo[iVar7].tStatsResult.pRGBIR = pvVar15;
                                iVar9 = CameraIspAlgo_Do3ASyncStats(g_tIspMidHandler.tFrameStatsInfo + iVar7);
                                ppIVar19 = g_tIspMidHandler.pChData;
                                do
                                {
                                    ppIVar20 = ppIVar19 + 1;
                                    pIVar16 = *ppIVar19;
                                    if (((pIVar16 != NULL) && (pIVar16->bChEnabled != 0)) && (pIVar16->eChGroupID == pChData_00->eChGroupID))
                                    {
                                        if (iVar9 == 0)
                                        {
                                            pIVar17 = &pIVar16->tRefStatisticsBuf;
                                            pIVar23 = pIVar18;
                                            pIVar16->tRefStatisticsBuf = *pIVar18;
                                        }
                                        ppIVar20[iVar7 * 0x2d + 0x2c] = NULL;
                                    }
                                    ppIVar19 = ppIVar20;
                                } while (ppIVar20 != (IspMidChData_t **)g_tIspMidHandler.nFlagCus3A);
                                if (iVar9 == 0)
                                {
                                    bVar2 = true;
                                }
                                g_tIspMidHandler.tFrameStatsInfo[iVar7].u32ChSyncNum = 0;
                            }
                        }
                    }
                    (pChData_00->tDbgInfo).nCount = (pChData_00->tDbgInfo).nCount + 1;
                    DrvIsp_HDRReadDynamicAlign(handle,0,(pChData_00->IqHDR).nalignGain);
                    DrvIsp_DNRReadIQNoiseEst(handle,0,&(pChData_00->IqNE0).dummy0);
                    if (pChData_00->nCtrlFlag & 0x10)
                    {
                        uVar21 = (u32)pChData_00->nFrameCount;
                        uVar22 = *(u32 *)((int)&pChData_00->nFrameCount + 4);
                        uVar14 = uVar22;
                        uVar6 = uVar21;
                        if (uVar22 == 0 && uVar21 < 0x11)
                        {
                            uVar6 = 0x11;
                            uVar14 = 0;
                        }
                        uVar14 = (uVar14 - 1) + (u32)(0xf < uVar6);
                        do
                        {
                            if ((uVar21 == 0 && uVar22 == 0) || (IVar10 = IspMidWorkExecute(&pChData_00->tIspMidWorkQ,(((u64)(u32)(uVar22) << 32) | (u32)(uVar21)), ISPMID_WORK_PARAM_TYPE_AE_OUTPUT,1), IVar10 == ISPMID_WORK_OK)) break;
                            bVar25 = uVar21 != 0;
                            uVar21 = uVar21 - 1;
                            uVar22 = (uVar22 - 1) + (u32)bVar25;
                            bVar25 = uVar14 <= uVar22;
                            if (uVar22 == uVar14)
                            {
                                bVar25 = uVar6 - 0x10 <= uVar21;
                            }
                        } while (bVar25);
                    }
                    uVar4 = IspMid_IsHdrDivideMode(pChData_00);
                    if (((uVar4 == 0) || (uVar4 = IspMid_IsHdrLefFrame(pChData_00), uVar4 != 1)) || (uVar6 = DrvIsp_Vif_GetHdrChOffset(), uVar24 != uVar6))
                    {
                        if (bVar1) goto LAB_0004335a;
LAB_0004325c:
                        uVar26 = DrvVif_GetSensorFrmCnt64(uVar24);
                    }
                    else
                    {
                        if (!bVar1)
                        {
                            uVar6 = DrvIsp_Vif_GetHdrChOffset();
                            uVar24 = uVar24 - uVar6;
                            goto LAB_0004325c;
                        }
LAB_0004335a:
                        uVar26 = 0;
                    }
                    pChData_00->nCurSensorFID = uVar26;
                    uVar4 = IspMid_IsSync3AMode(pChData_00);
                    if (uVar4 == 0)
                    {
                        iVar7 = (int)pChData_00->nLast3ASensorFID;
                        iVar9 = *(int *)((int)&pChData_00->nLast3ASensorFID + 4);
                        if (iVar9 == *(int *)((int)&pChData_00->nCurSensorFID + 4) && iVar7 == (int)pChData_00->nCurSensorFID)
                        {
                            if (iVar7 == 0 && iVar9 == 0)
                            {
                                bVar2 = true;
                            }
                        }
                        else
                        {
                            bVar2 = true;
                        }
                    }
                    if ((((pChData_00->nCtrlFlag & 0x70) != 0) && ((pChData_00->nFlagCus3A & 0x1a) != 0)) && ((tFrameInfo.bUpdateCusIQ & 0xc0) != 0x80))
                    {
                        IspmidFrameEvent(nCh,0);
                    }
                    if ((bVar2) && ((pChData_00->nFlagCus3A & 2) == 0))
                    {
                        CameraIspAlgo_IQProcFrame(nCh,pChData_00,0,0);
                        uVar4 = IspMid_IsSync3AMode(pChData_00);
                        if (uVar4 != 0)
                        {
                            uVar24 = 0;
                            ppIVar19 = g_tIspMidHandler.pChData;
                            do
                            {
                                pIVar16 = *ppIVar19;
                                if ((((pIVar16 != NULL) && (pIVar16->bChEnabled != 0)) && (nCh != uVar24)) && (pIVar16->eChGroupID == pChData_00->eChGroupID))
                                {
                                    memcpy(&(pIVar16->tAe).tAeOutput,&(pChData_00->tAe).tAeOutput,0x90);
                                    memcpy(&((*ppIVar19)->tAwb).tAwbOutput,&(pChData_00->tAwb).tAwbOutput,0x44);
                                    uVar6 = (*ppIVar19)->nCtrlFlag;
                                    (*ppIVar19)->nCtrlFlag = uVar6 & 0xffffffcf;
                                    uVar4 = IspMid_IsSync3AMode(pChData_00);
                                    CameraIspAlgo_IQProcFrame(uVar24,*ppIVar19,0,uVar4);
                                    (*ppIVar19)->nCtrlFlag = uVar6;
                                }
                                uVar24 = uVar24 + 1;
                                ppIVar19 = ppIVar19 + 1;
                            } while (uVar24 != 4);
                        }
                    }
                }
                iVar7 = BufPoolPut(pChData_00->hHwStatisticsBufPoolHandler,tFrameInfo.hStatisBuf);
                if (iVar7 == 0)
                {
                    (pChData_00->tDbgInfo).nStatistBufPutCnt = (pChData_00->tDbgInfo).nStatistBufPutCnt + 1;
                }
                uVar5 = DrvIsp_GetRdmaFenceID(handle,ISP_DMA_PIPE0);
            } while ((u16)pChData_00->u32RdmaFenceId < uVar5);
        }
    }
}

static void FrameDoneProcRealTimeMode(IspMidChData_t *pChData, u32 nSerialCh)
{
    ISP_DRV_HANDLE hIsp;

    if (IspLogGetEn() & ISP_LOG_ISR)
        IspLogPrintTimeStamp("FE_P+");

    hIsp = DrvIsp_GetHandle();
    if (!hIsp)
    {
        ISPMID_ERR("%s, NULL handle!\n", __FUNCTION__);
        return;
    }

    if (pChData->tHwStatisticsBufPoolInfo.nVirt)
    {
        DrvIsp_CopyStatisBufInfo(hIsp, &pChData->tRefStatisticsBuf);

        g_tIspMidHandler.tMemAlloc.flush_cache((void *)pChData->tHwStatisticsBufPoolInfo.nVirt, DrvIsp_HWBufferAllocSize());
    }

    pChData->tDbgInfo.nCount++;

    if (IspLogGetEn() & ISP_LOG_ISR)
        IspLogPrintTimeStamp("FE_P-");
}

void FrameDoneProc(void *pData, void *pParam)
{
    IspMidHandle_t *ptIspMidHandler = (IspMidHandle_t *)pData;
    IspMidChData_t *pChData;
    u32 nSerialCh;

    CamOsMutexLock(&ptIspMidHandler->tGlobalLock);

    nSerialCh = ptIspMidHandler->nCurSerialCh;
    if (nSerialCh < 4)
    {
        pChData = ptIspMidHandler->pChData[nSerialCh];
        if (!pChData)
        {
            ISPMID_ERR("[%s] pChData is NULL: %d\n", __FUNCTION__, nSerialCh);
        }
        else if (pChData->bChEnabled && !(g_nIspSkipFuncFlag & 0x2))
        {
            if (IspMid_IsFrameMode(pChData->eRunningMode))
            {
                FrameDoneProcFrameMode(pChData, (u32)pParam);
            }
            else
            {
                FrameDoneProcRealTimeMode(pChData, nSerialCh);
            }
        }
    }

    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);
}

void CameraIspCmdq_EnableTrigBus(void)
{
    ISP_DRV_HANDLE handle;

    handle = DrvIsp_GetHandle();
    if (g_tIspMidHandler.pLocalMhalCmdQ != NULL)
    {
        DrvIsp_ClrCmdqIrq(handle,1);
        DrvIsp_MaskCmdqIrq(handle,1,0);
        (*(g_tIspMidHandler.pLocalMhalCmdQ)->MHAL_CMDQ_CmdqAddWaitEventCmd) (g_tIspMidHandler.pLocalMhalCmdQ,E_MHAL_CMDQEVE_ISP_TRIG);
        return;
    }
}

void FrameStartProc(void *pData, void *pParam)
{
    IspMidHandle_t *ptIspMidHandler = (IspMidHandle_t *)pData;
    IspMidChData_t *pChData;
    u32 u32CurrentFrameCnt;
    ISP_DRV_HANDLE hIsp;
    unsigned int nVifCh;
    u32 nSerialCh;
    MS_BOOL bSkipFrameEn = 0;

    CamOsMutexLock(&ptIspMidHandler->tGlobalLock);

    nSerialCh = ptIspMidHandler->nCurSerialCh;
    if (nSerialCh >= 4)
        goto FrameStartProc_End;

    hIsp = DrvIsp_GetHandle();
    pChData = ptIspMidHandler->pChData[nSerialCh];
    if (!pChData || !hIsp)
    {
        ISPMID_ERR("[%s] pChData is NULL: %d\n", __FUNCTION__, nSerialCh);
        goto FrameStartProc_End;
    }

    if (!pChData->bChEnabled)
        goto FrameStartProc_End;

    if (IspMid_IsFrameMode(pChData->eRunningMode))
        goto FrameStartProc_End;

    if (IspLogGetEn() & 0x4)
        IspLogPrintTimeStamp("FS_P+");

    pChData->nFrameCount++;

    if (pChData->nFrameCount < 4)
        goto FrameStartProc_End;

    bSkipFrameEn = (g_nIspSkipFuncFlag & 0x2) ? 1 : 0;
    if (bSkipFrameEn)
        goto FrameStartProc_End;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData);

    if (!IspMid_IsFrameMode(pChData->eRunningMode) && ptIspMidHandler->nCmdQBufMode)
    {
        u16 u16CurFence;
        static unsigned int nsCheckCmdQTimeOutCounter = 0;

        u16CurFence = DrvIsp_GetDebugFenceID(hIsp, 2);
        if (u16CurFence < gu16CmdIspIdleFenceId)
        {
            ISPMID_INFO("[Skip IQ]F0: (%u , %u)\n", gu16CmdIspIdleFenceId, u16CurFence);
            bSkipFrameEn = 1;
            if (nsCheckCmdQTimeOutCounter < 300)
                nsCheckCmdQTimeOutCounter++;
            else
            {
                nsCheckCmdQTimeOutCounter = 0;
                gu16CmdIspIdleFenceId = u16CurFence;
                CameraIspCmdqBuffer_CleanCmdq();
            }
        }
        else
        {
            nsCheckCmdQTimeOutCounter = 0;
        }

        if (CameraIspCmdqBuffer_GetNextWrBufPtr(pChData) == -1)
            goto FrameStartProc_End;

        if (bSkipFrameEn != 1)
            CameraIsp_MaskIspInput(pChData->eRunningMode, CameraIsp_VifCh2IspPipe(nVifCh, pChData), 1);
    }

    if (pChData->nCtrlFlag & 0x10)
    {
        IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 0);
        if (!pChData->bChEnabled)
            goto FrameStartProc_End;
    }

    IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_3A, 0);
    if (!pChData->bChEnabled)
        goto FrameStartProc_End;

    if (bSkipFrameEn)
        goto FrameStartProc_End;

    CameraIspAlgo_AWB_SwitchSourceHdrPipe(nSerialCh, pChData);
    if (!pChData->bChEnabled)
        goto FrameStartProc_End;

    DrvIsp_HDRReadDynamicAlign(hIsp, 0, pChData->IqHDR.nalignGain);
    if (!pChData->bChEnabled)
        goto FrameStartProc_End;

    DrvIsp_DNRReadIQNoiseEst(hIsp, 0, (u16 *)&pChData->IqNE0);
    if (!pChData->bChEnabled)
        goto FrameStartProc_End;

    u32CurrentFrameCnt = (u32)pChData->nFrameCount % pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal;
    CameraIspAlgo_UpdateIQ(pChData, &pChData->tRefStatisticsBuf, pChData->nFrameCount);
    if (!pChData->bChEnabled)
        goto FrameStartProc_End;

    if (((1 << u32CurrentFrameCnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe) && !(pChData->nFlagCus3A & 0x2))
    {
        if (pChData->tAe.tAeOutput.Change && (pChData->nCtrlFlag & 0x10))
        {
            CameraIsp_AddSensorShutterGainWorkQueue(nVifCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff);
            if (!pChData->bChEnabled)
                goto FrameStartProc_End;
        }
    }

    if ((pChData->nCtrlFlag & 0x1) && (pChData->IqNE0.dummy2 != 0xDB))
    {
        CameraIsp_AddDGainWorkQueue(nSerialCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uIspGainFrmCntDiff);
        if (!pChData->bChEnabled)
            goto FrameStartProc_End;
    }

    if (pChData->nFlagCus3A & 0xA)
    {
        if (pChData->nFrameCount)
            CameraIsp_AddIqShadowWorkQueue(nSerialCh, pChData, pChData->nFrameCount - 1, pChData->tIsp_3A_FrameCnt.uApplyIQFrmCntDiff, eCameraIqGroup0_FS);
    }
    else
    {
        CameraIsp_AddIqShadowWorkQueue(nSerialCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uApplyIQFrmCntDiff, eCameraIqGroup0_FS);
    }
    if (!pChData->bChEnabled)
        goto FrameStartProc_End;

    if ((pChData->nCtrlFlag & 0x10) && !(pChData->nFlagCus3A & 0x2))
    {
        IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 0);
        CameraIsp_SensorAeNotify(nVifCh, pChData, SENSOR_FRAME_ACTIVE);
        if (!pChData->bChEnabled)
            goto FrameStartProc_End;
    }

    IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_3A, 0);

    _CameraIsp_ApplyIQ(&g_tIspMidHandler, nSerialCh, eCameraIqGroup0_FE, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);

    if (!IspMid_IsFrameMode(pChData->eRunningMode) && ptIspMidHandler->nCmdQBufMode)
    {
        CameraIsp_MaskIspInput(pChData->eRunningMode, CameraIsp_VifCh2IspPipe(nVifCh, pChData), 0);
        CameraIspCmdqBuffer_FinishBufferWrite(pChData);
    }

    if ((pChData->nCtrlFlag & 0x70) && (pChData->nFlagCus3A & 0x1A))
        IspmidFrameEvent(g_tIspMidHandler.nCurSerialCh, 0);

FrameStartProc_End:
    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);

    if (IspLogGetEn() & 0x4)
        IspLogPrintTimeStamp("FS_P-");
}

void CameraIsp_UpdateFPS(IspMidChData_t *pChData)
{
    u32 cur_time;
    u32 dt;

    cur_time = CameraGetCurTime(CAM_OS_TIME_DIFF_MS);
    pChData->u32CurFrameCnt++;
    pChData->u32TimeDiff = (pChData->u32CurTime != cur_time) ? (cur_time - pChData->u32CurTime) : 0;
    pChData->u32CurTime = cur_time;

    if (!pChData->u32PreTime)
    {
        pChData->u32PreTime = cur_time;
        pChData->u32PreFrameCnt = 0;
    }
    else
    {
        if ((cur_time >= pChData->u32PreTime) && (pChData->u32CurFrameCnt >= pChData->u32PreFrameCnt))
        {
            if (cur_time < pChData->u32PreTime + 1000)
                return;

            dt = cur_time - pChData->u32PreTime;
            pChData->fps = (pChData->u32CurFrameCnt - pChData->u32PreFrameCnt) * 1000 / (dt ? dt : 1);
        }

        pChData->u32PreTime = cur_time;
        pChData->u32PreFrameCnt = pChData->u32CurFrameCnt;
    }
}

int CameraContextSwitchIspPipeActive(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo)
{
    int (*p_Var1)();
    struct MHAL_CMDQ_CmdqInterface_s *pCmdqIF;
    u16 uVar2;
    u8 uVar3;
    u16 uVar4;
    ISP_DRV_HANDLE handle;
    u32 uVar5;
    BufHandle hBuf;
    u32 uVar6;
    int iVar7;
    u32 uVar8;
    u32 uVar9;
    u32 nSize;
    u32 uVar10;
    ISP_DRV_HANDLE handle_00;
    IspInOutAttr_t *ptIspAttr;
    u32 uVar11;
    ISP_AWB_SOURCE_SELECT eAwbSrcSel;
    IspMidWorkResult_e IVar12;
    bool bVar13;
    u64 uVar14;
    u64 uVar15;
    ProcFrameInfo_t tFrameInfo;

    uVar10 = (u32)nMetaInfo;
    uVar11 = (u32)(nMetaInfo >> 0x20) & 0xffff;
    handle = DrvIsp_GetHandle();
    pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
    uVar5 = IspLogGetEn();
    if ((uVar5 & 8) != 0)
    {
        CamOsPrintf("[%s][F:%d, %d][nCmdQBufMode: %d][pCurMhalCmdQ: %p]\n", "CameraContextSwitchIspPipeActive",g_tIspMidHandler.nRdmaFenceID,uVar10, g_tIspMidHandler.nCmdQBufMode,g_tIspMidHandler.pCurMhalCmdQ);
    }
    if (handle == (ISP_DRV_HANDLE)0x0)
    {
        uVar5 = IspLogGetEn();
        if (uVar5 & 0x2)
        {
            CamOsPrintf("%s, NULL handle!\n","CameraContextSwitchIspPipeActive");
        }
        return -1;
    }
    hBuf = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);
    if (hBuf == (BufHandle)0x0)
    {
        uVar5 = IspLogGetEn();
        if (uVar5 & 0x2)
        {
            uVar5 = DrvIsp_GetIrqsCnt(6);
            uVar6 = DrvIsp_GetFrameDoneIrqsCnt(nSerialCh);
            iVar7 = IspFrameCtxtRingBufStatus(g_tIspMidHandler.hProcFrameQueue);
            CamOsPrintf("[C1]Total_FrameDoneIsr=%d, Ch_FrameDoneIsr=%d, FrameCtx=%d\n",uVar5,uVar6,iVar7);
        }
        uVar5 = IspLogGetEn();
        if (uVar5 & 0x2)
        {
            CamOsPrintf("[C1][---%s---], hStatsBuf NULL handle! nCh = %d, Get=%d, Put=%d\n", "CameraContextSwitchIspPipeActive",nSerialCh,(pChData->tDbgInfo).nStatistBufGetCnt ,(pChData->tDbgInfo).nStatistBufPutCnt);
        }
        uVar5 = IspLogGetEn();
        if (uVar5 & 0x2)
        {
            CamOsPrintf("[C1]nMetaInfo=%lld, ChData-FDProcId=%lld\n", nMetaInfo, pChData->u64FDProcFrameID);
        }
        uVar5 = IspLogGetEn();
        uVar2 = (u16)g_tIspMidHandler.nFDLastRdmaFenceID;
        if (uVar5 & 0x2)
        {
            uVar4 = DrvIsp_GetRdmaFenceID(handle,ISP_DMA_PIPE0);
            CamOsPrintf("[C1]FDLastRdmaFenceId=%d, GetRdmaFenceId=%d\n",uVar2,uVar4);
        }
        uVar5 = IspLogGetEn();
        if (uVar5 & 0x2)
        {
            CamOsPrintf("[C1]Global FrameCount=%d, ChData-FrameCount=%d\n", g_tIspMidHandler.nFrameDoneProcFrameModeCounter,(int)pChData->nFrameCount);
        }
        FrameDoneProcFrameMode(NULL,0);
        hBuf = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);
        if (hBuf == (BufHandle)0x0)
        {
            uVar5 = IspLogGetEn();
            if (uVar5 & 0x2)
            {
                uVar5 = DrvIsp_GetIrqsCnt(6);
                uVar6 = DrvIsp_GetFrameDoneIrqsCnt(nSerialCh);
                iVar7 = IspFrameCtxtRingBufStatus(g_tIspMidHandler.hProcFrameQueue);
                CamOsPrintf("Total_FrameDoneIsr=%d, Ch_FrameDoneIsr=%d, FrameCtx=%d\n",uVar5,uVar6,iVar7);
            }
            uVar5 = IspLogGetEn();
            if (uVar5 & 0x2)
            {
                CamOsPrintf("[---%s---], hStatsBuf NULL handle! nCh = %d, Get=%d, Put=%d\n", "CameraContextSwitchIspPipeActive",nSerialCh, (pChData->tDbgInfo).nStatistBufGetCnt,(pChData->tDbgInfo).nStatistBufPutCnt);
            }
            uVar5 = IspLogGetEn();
            if (uVar5 & 0x2)
            {
                CamOsPrintf("nMetaInfo=%lld, ChData-FDProcId=%lld\n",((u64)uVar11 << 32) | uVar10, pChData->u64FDProcFrameID);
            }
            uVar5 = IspLogGetEn();
            uVar2 = (u16)g_tIspMidHandler.nFDLastRdmaFenceID;
            if (uVar5 & 0x2)
            {
                uVar4 = DrvIsp_GetRdmaFenceID(handle,ISP_DMA_PIPE0);
                CamOsPrintf("FDLastRdmaFenceId=%d, GetRdmaFenceId=%d\n",uVar2,uVar4);
            }
            uVar5 = IspLogGetEn();
            if (uVar5 & 0x2)
            {
                CamOsPrintf("Global FrameCount=%d, ChData-FrameCount=%d\n", g_tIspMidHandler.nFrameDoneProcFrameModeCounter,(int)pChData->nFrameCount);
            }
            CamOsPanic("BUG_ON(hStatsBuf == NULL); HW buffer can\'t be NULL");
        }
    }
    (pChData->tDbgInfo).nStatistBufGetCnt = (pChData->tDbgInfo).nStatistBufGetCnt + 1;
    uVar8 = BufGetMiuAddr(hBuf);
    uVar9 = BufGetVirtAddr(hBuf);
    nSize = BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler);
    uVar5 = 1;
    DrvIsp_HWBufferAssign(handle,uVar8,uVar9,nSize,1);
    pChData->hRefStatisticsBufHandler = hBuf;
    memset(((u8 *)&tFrameInfo + 0x4),0,0x44);
    *(u32 *)&tFrameInfo.nFenceID = g_tIspMidHandler.nRdmaFenceID;
    tFrameInfo.nCh = nSerialCh;
    *(u32 *)&tFrameInfo.nFrameID = uVar10;
    *(u32 *)((char *)&tFrameInfo.nFrameID + 4) = uVar11;
    tFrameInfo.hStatisBuf = hBuf;
    tFrameInfo.bUpdateCusIQ = (u8)(nMetaInfo >> 0x30) & 0xc0;
    DrvIsp_GetStatisBufInfo(handle,&tFrameInfo.tStatsBufInfo);
    p_Var1 = g_tIspMidHandler.tMemAlloc.flush_cache;
    if (tFrameInfo.tStatsBufInfo.pAE0 != NULL)
    {
        uVar6 = DrvIsp_HWBufferAllocSize();
        (*p_Var1)(tFrameInfo.tStatsBufInfo.pAE0,uVar6);
    }
    if (pChData->nCntDrop3A != 0)
    {
        tFrameInfo.bBypass3AProc = 1;
        uVar10 = IspLogGetEn();
        if (uVar10 & 0x1)
        {
            CamOsPrintf("[%d][%d] Drop 3A\n",nSerialCh,pChData->nCntDrop3A);
        }
        pChData->nCntDrop3A = pChData->nCntDrop3A - 1;
    }
    if (((((pChData->nCtrlFlag & 4) != 0) && ((pChData->IqNE0).dummy2 != 0xdb)) && (tFrameInfo.nMloadBufID = IspMLoadNextFrame(pChData->hMload), tFrameInfo.nMloadBufID < 0)) && (uVar10 = IspLogGetEn(), (uVar10 & 0x2) != 0))
    {
        CamOsPrintf("%s, line:%d\n","CameraContextSwitchIspPipeActive",0x15e0);
    }
    uVar10 = *(u32 *)((int)&pChData->u64CtxProcFrameID + 4);
    bVar13 = uVar10 <= *(u32 *)((char *)&tFrameInfo.nFrameID + 4);
    if (*(u32 *)((char *)&tFrameInfo.nFrameID + 4) == uVar10)
    {
        bVar13 = (u32)pChData->u64CtxProcFrameID <= (u32)tFrameInfo.nFrameID;
    }
    if (!bVar13)
    {
        IspMidWorkFlush(&pChData->tIspMidWorkQ);
        uVar10 = IspLogGetEn();
        if (uVar10 & 0x1)
        {
            uVar5 = (u32)tFrameInfo.nFrameID;
            CamOsPrintf("[%d] LastMeta: %lld, CurMeta: %lld\n",nSerialCh,pChData->u64CtxProcFrameID, tFrameInfo.nFrameID);
        }
    }
    bVar13 = 3 < pChData->nSensorID;
    if (bVar13)
    {
        uVar6 = 0;
    }
    else
    {
        uVar10 = CameraIsp_GetVifChBySensorId(pChData);
        uVar6 = uVar10 & 0xff;
    }
    uVar3 = IspMid_IsHdrDivideMode(pChData);
    if (((uVar3 == 0) || (uVar3 = IspMid_IsHdrLefFrame(pChData), uVar3 != 1)) || (uVar10 = DrvIsp_Vif_GetHdrChOffset(), uVar6 != uVar10))
    {
        if (bVar13) goto LAB_000439d2;
LAB_0004377a:
        uVar14 = DrvVif_GetSensorFrmCnt64(uVar6);
    }
    else
    {
        if (!bVar13)
        {
            uVar10 = DrvIsp_Vif_GetHdrChOffset();
            uVar6 = uVar6 - uVar10;
            goto LAB_0004377a;
        }
LAB_000439d2:
        uVar14 = 0;
    }
    pChData->u64CurVifFrameCnt = uVar14;
    ptIspAttr = &pChData->tIspAttr;
    *(u32 *)&pChData->u64CtxProcFrameID = (u32)tFrameInfo.nFrameID;
    *(u32 *)((int)&pChData->u64CtxProcFrameID + 4) = *(u32 *)((char *)&tFrameInfo.nFrameID + 4);
    CameraIsp_UpdateFPS(pChData);
    Camera3DNR_Init(pChData,&pChData->stDnrAttr,ptIspAttr,pChData->n3DnrLevel);
    Camera3DNR_Enable(pChData->n3DnrLevel);
    DrvIsp_SetWdrClk(handle,1);
    CameraIspAlgo_WDR_Init (pChData,(u32)(pChData->tIspAttr).u16IQWidth,(u32)(pChData->tIspAttr).u16IQHeight);
    CameraIspAlgo_3A_IQ_Config(nSerialCh,pChData,ptIspAttr);
    DrvIsp_InOutModeConfig(handle,ptIspAttr);
    uVar15 = (((u64)((u32)((u32)pChData->nFrameCount) % (u32)((pChData->tIsp_3A_FrameCnt).nISP3AFramePeriodTotal)) << 32) | ((u32)((u32)pChData->nFrameCount) / (u32)((pChData->tIsp_3A_FrameCnt).nISP3AFramePeriodTotal)));
    if ((((1 << ((u32)(uVar15 >> 0x20) & 0xff) & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAwb) != 0) && ((pChData->nCtrlFlag & 0x20) != 0)) && ((handle_00 = DrvIsp_GetHandle(), pChData != NULL && (((pChData->bChEnabled != 0 && (handle_00 != (ISP_DRV_HANDLE)0x0)) && (uVar3 = IspMid_IsEnableHdrPipe(pChData->eRunningMode), uVar3 != 0))))))
    {
        if (pChData->eAwbSrcSel == AWB_SOURCE_P0_OBC_BF_HDR)
        {
            eAwbSrcSel = AWB_SOURCE_P1_OBC_BF_HDR;
        }
        else
        {
            eAwbSrcSel = AWB_SOURCE_P0_OBC_BF_HDR;
        }
        DrvIsp_AWB_StatisticConfigHDR(handle_00,ptIspAttr,eAwbSrcSel);
        DrvIsp_AWB_SwitchHwBuffForHdrPipe(handle_00,eAwbSrcSel == AWB_SOURCE_P1_OBC_BF_HDR);
        pChData->eAwbSrcSel = eAwbSrcSel;
    }
    DrvIsp_SetRdmaFenceID (handle,ISP_DMA_PIPE1,~((u16)~(u16)((nSerialCh << 0x11) >> 0x10) >> 1));
    if (pChData->u32CurFrameCnt < 2)
    {
        DrvIsp_ClrCmdqIrq(handle,0x40);
    }
    pChData->nApplyIQFsResult = -1;
    pChData->nApplyIQFeResult = -1;
    if ((g_tIspMidHandler.nCmdQBufMode == 0) && (pCmdqIF != NULL))
    {
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        iVar7 = CameraIspCmdqBuffer_GetNextWrBufPtr(pChData);
        if ((iVar7 == -1) && (uVar10 = IspLogGetEn(), (uVar10 & 0x2) != 0))
        {
            CamOsPrintf("Isp cmdq get next write buffer pointer failed\n");
        }
    }
    uVar10 = (u32)tFrameInfo.nFrameID;
    uVar11 = *(u32 *)((char *)&tFrameInfo.nFrameID + 4);
    if (3 < pChData->nSensorID)
    {
        uVar10 = (u32)pChData->nFrameCount;
        uVar11 = *(u32 *)((int)&pChData->nFrameCount + 4);
    }
    uVar8 = uVar10;
    if (uVar11 == 0 && uVar10 < 0x11)
    {
        uVar8 = 0x11;
    }
    IVar12 = ISPMID_WORK_FAIL;
    uVar9 = uVar11;
    if (uVar11 == 0 && uVar10 < 0x11)
    {
        uVar9 = 0;
    }
    uVar9 = (uVar9 - 1) + (u32)(0xf < uVar8);
    do
    {
        if (uVar10 == 0 && uVar11 == 0) break;
        uVar5 = 2;
        IVar12 = IspMidWorkExecute(&pChData->tIspMidWorkQ,(((u64)(u32)(uVar11) << 32) | (u32)(uVar10)), ISPMID_WORK_PARAM_TYPE_3A,1);
        if (IVar12 == ISPMID_WORK_OK) break;
        bVar13 = uVar10 != 0;
        uVar10 = uVar10 - 1;
        uVar11 = (uVar11 - 1) + (u32)bVar13;
        bVar13 = uVar9 <= uVar11;
        if (uVar11 == uVar9)
        {
            bVar13 = uVar8 - 0x10 <= uVar10;
        }
    } while (bVar13);
    uVar8 = IspLogGetEn();
    if (uVar8 & 0x8)
    {
        uVar5 = (u32)tFrameInfo.nFrameID;
        CamOsPrintf("[%d]Meta: [%lld][%lld, %lld]\n",nSerialCh,pChData->u64CurVifFrameCnt, tFrameInfo.nFrameID, ((u64)uVar11 << 32) | uVar10);
    }
    if (IVar12 == ISPMID_WORK_FAIL)
    {
        if (pChData->nApplyIQFsResult != 0) goto LAB_000439e0;
LAB_000439f6:
        if (pChData->nApplyIQFeResult != 0) goto LAB_000439fc;
    }
    else
    {
        if (pChData->nApplyIQFsResult != 0)
        {
LAB_000439e0:
            pChData->u32ApplyIQFsLostCnt = pChData->u32ApplyIQFsLostCnt + 1;
            _CameraIsp_ApplyIQ(&g_tIspMidHandler, nSerialCh, eCameraIqGroup0_FS, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
            goto LAB_000439f6;
        }
        if (pChData->nApplyIQFeResult == 0) goto LAB_0004396e;
LAB_000439fc:
        pChData->u32ApplyIQFeLostCnt = pChData->u32ApplyIQFeLostCnt + 1;
        _CameraIsp_ApplyIQ(&g_tIspMidHandler, nSerialCh, eCameraIqGroup0_FE, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
    }
    uVar5 = IspLogGetEn();
    if (uVar5 & 0x8)
    {
        CamOsPrintf("[%d] def IQ(%d,%d), Vif: %lld, Meta: %lld, LastFID: %lld\n",nSerialCh, pChData->ntIq_active_index,pChData->ntIqPerFrame_active_index, pChData->u64CurVifFrameCnt, tFrameInfo.nFrameID, ((u64)uVar11 << 32) | uVar10);
    }
    if ((pChData->nCtrlFlag & 4) != 0)
    {
        IVar12 = ISPMID_WORK_OK;
    }
LAB_0004396e:
    if ((g_tIspMidHandler.nCmdQBufMode == 0) && (pCmdqIF != NULL))
    {
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
        CameraIspCmdqBuffer_FinishBufferWrite(pChData);
        if ((IVar12 == ISPMID_WORK_OK && g_tIspMidHandler.nCmdQBufMode == 0) && (((pChData->nCtrlFlag & 0x4) != 0 && ((pChData->IqNE0).dummy2 != 0xdb))))
        {
            CameraIspAddCmdqWaitEventCmd(pCmdqIF,E_ISP_CMDQ_IRQ_MLOAD_DONE);
            DrvIsp_ClrCmdqIrq(handle,0x40);
        }
    }
    g_tIspMidHandler.nCurSerialCh = nSerialCh;
    iVar7 = IspFrameCtxtRingBufPush(g_tIspMidHandler.hProcFrameQueue,&tFrameInfo);
    if ((iVar7 < 0) && (uVar5 = IspLogGetEn(), (uVar5 & 0x2) != 0))
    {
        CamOsPrintf("[ISPMID] Processing frame queue full.\n");
    }
    return 0;
}

int CameraContextSwitchIspPipeBypass(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo)
{
    u8 bVar1;
    ISP_DRV_HANDLE handle;
    u32 uVar2;
    int iVar3;
    int iVar4;
    u64 uVar5;
    ProcFrameInfo_t tFrameInfo;

    bVar1 = (u8)(nMetaInfo >> 0x30) & 0xc0;
    handle = DrvIsp_GetHandle();
    if (handle == (ISP_DRV_HANDLE)0x0)
    {
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x2)
        {
            CamOsPrintf("%s, NULL handle!\n","CameraContextSwitchIspPipeBypass");
        }
        iVar4 = -1;
    }
    else
    {
        uVar2 = (u32)(nMetaInfo >> 0x20) & 0xffff;
        memset(((u8 *)&tFrameInfo + 0x4),0,0x44);
        *(u32 *)&tFrameInfo.nFenceID = g_tIspMidHandler.nRdmaFenceID;
        tFrameInfo.nCh = nSerialCh;
        *(u32 *)&tFrameInfo.nFrameID = (int)nMetaInfo;
        *(u32 *)((char *)&tFrameInfo.nFrameID + 4) = uVar2;
        tFrameInfo.bUpdateCusIQ = bVar1;
        if (pChData->nSensorID < 4)
        {
            uVar2 = CameraIsp_GetVifChBySensorId(pChData);
            uVar5 = DrvVif_GetSensorFrmCnt64(uVar2 & 0xff);
        }
        else
        {
            uVar5 = 0;
        }
        pChData->u64CurVifFrameCnt = uVar5;
        *(u32 *)&pChData->u64CtxProcFrameID = (u32)tFrameInfo.nFrameID;
        *(u32 *)((int)&pChData->u64CtxProcFrameID + 4) = *(u32 *)((char *)&tFrameInfo.nFrameID + 4);
        CameraIsp_UpdateFPS(pChData);
        DrvIsp_SetWdrClk(handle,0);
        iVar4 = DrvIsp_ApplyIspBypassMode(handle);
        CameraISP_AddDGainBypassModeWorkQueue(nSerialCh,pChData,pChData->nFrameCount,0);
        IspMidWorkExecute(&pChData->tIspMidWorkQ,pChData->nFrameCount,ISPMID_WORK_PARAM_TYPE_3A,1);
        Camera3DNR_Init(pChData,&pChData->stDnrAttr,&pChData->tIspAttr,pChData->n3DnrLevel);
        Camera3DNR_Enable(pChData->n3DnrLevel);
        DrvIsp_InOutModeConfig(handle,&pChData->tIspAttr);
        g_tIspMidHandler.nCurSerialCh = nSerialCh;
        iVar3 = IspFrameCtxtRingBufPush(g_tIspMidHandler.hProcFrameQueue,&tFrameInfo);
        if (iVar3 < 0)
        {
            uVar2 = IspLogGetEn();
            if (uVar2 & 0x2)
            {
                CamOsPrintf("[ISPMID] Processing frame queue full.\n");
            }
        }
    }
    return iVar4;
}

int CameraContextSwitch(u32 nSerialCh, u64 nMetaInfo)
{
    IspMidChData_t *pChData;
    int iRetVal = 0;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pChData = g_tIspMidHandler.pChData[nSerialCh];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%u data:%p\n", __FUNCTION__, nSerialCh, pChData);
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return -1;
    }

    if (IspMid_IsFrameMode(pChData->eRunningMode))
    {
        pChData->tDbgInfo.nContextSwitch++;
        g_tIspMidHandler.nRdmaFenceID++;
        g_tIspMidHandler.u32CmdQWriteBufIndex = 0;

        if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData))
        {
            iRetVal = CameraContextSwitchIspPipeBypass(nSerialCh, pChData, nMetaInfo);
        }
        else
        {
            iRetVal = CameraContextSwitchIspPipeActive(nSerialCh, pChData, nMetaInfo);
        }

        if (iRetVal)
        {
            ISPMID_ERR("%s, error!\n", __FUNCTION__);
        }
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return iRetVal;
}

static s32 CameraMemAlloc(u8 *pu8Name, u32 nSize, u64 *pPtr)
{
    CamOsRet_e eRet;
    void *_pVirtPtr;
    void *_pPhysPtr;
    void *_pMiuPtr;

    eRet = CamOsDirectMemAlloc((const char *)pu8Name, nSize, &_pVirtPtr, &_pPhysPtr, &_pMiuPtr);

    *pPtr = (u32)_pMiuPtr;

    return (eRet == CAM_OS_OK) ? 0 : -1;
}

static s32 CameraMemFree(u64 u64MiuAddr)
{
    void *pPtr;
    CamOsRet_e eRet;

    pPtr = CamOsDirectMemMiuToPhys((void *)(u32)u64MiuAddr);
    eRet = CamOsDirectMemRelease(CamOsDirectMemPhysToVirt(pPtr), 0);

    return (eRet == CAM_OS_OK) ? 0 : -1;
}

static void *CameraMemMap(u64 u64MiuAddr, u32 u32Size, u8 bCache)
{
    void *pPtr;

    pPtr = CamOsDirectMemMiuToPhys((void *)(u32)u64MiuAddr);
    pPtr = CamOsDirectMemPhysToVirt(pPtr);
    return pPtr;
}

static void CameraMemUnmap(void *pVirtAddr)
{
}

static s32 CameraFlushCache(void *pVirtAddr, u32 u32Size)
{
    CamOsMemInvalidate(pVirtAddr, u32Size);

    return 0;
}

int CameraAllocDmaBuffer(void *ptMemAlloc, char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pVirtAddr, u32 *pMiuAddr, u8 bCache)
{
    s32 sVar1;
    u32 uVar2;
    void *pvVar3;
    int iVar4;
    u64 u64MiuAddr;

    u64MiuAddr = 0;
    sVar1 = (*g_tIspMidHandler.tMemAlloc.alloc)((u8 *)pName,nReqSize,&u64MiuAddr);
    if (sVar1 == 0)
    {
        pvVar3 = (*g_tIspMidHandler.tMemAlloc.map)(u64MiuAddr,nReqSize,bCache);
        *pVirtAddr = (u32)pvVar3;
        *pMiuAddr = (u32)u64MiuAddr;
        pvVar3 = (void *)(u32)u64MiuAddr;
        if (ptMemAlloc == NULL)
        {
            pvVar3 = CamOsDirectMemMiuToPhys((void *)(u32)u64MiuAddr);
        }
        *pPhysAddr = (u32)pvVar3;
        uVar2 = IspLogGetEn();
        iVar4 = 0;
        if (uVar2 & 0x8)
        {
            CamOsPrintf("[%s]Sz=0x%x , Vir=0x%x, Miu=0x%x, C=%d ==\n",pName,nReqSize,*pVirtAddr,*pMiuAddr, bCache);
        }
    }
    else
    {
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x2)
        {
            CamOsPrintf("[ISP] Failed to allocate physical memory, req size = 0x%X, err code = 0x%X\n", nReqSize,sVar1);
        }
        iVar4 = -1;
    }
    return iVar4;
}

int CameraFreeDmaBuffer(u32 nMiuAddr, u32 nVirt, u32 nBufSize)
{
    (*g_tIspMidHandler.tMemAlloc.flush_cache)((void *)nVirt,nBufSize);
    (*g_tIspMidHandler.tMemAlloc.unmap)((void *)nVirt);
    (*g_tIspMidHandler.tMemAlloc.free)((u64)nMiuAddr);
    return 0;
}

int CameraIsp_WorkQueueInit(IspMidChData_t *pChData, u32 u32OpenCnt)
{
    if (!pChData)
        return -1;

    if (IspMidWorkCreate(&pChData->tIspMidWorkQ) == ISPMID_WORK_FAIL)
        return -1;

    return 0;
}

int CameraIsp_WorkQueueFlush(IspMidChData_t *pChData, u32 u32OpenCnt, MS_BOOL bReOpenFlag)
{
    if (!pChData)
        return -1;

    if (u32OpenCnt == 0)
    {
        IspMidThreadWqFlush(&g_tIspMidHandler.tSensorWorkQ);
        if (!bReOpenFlag)
            IspFrameCtxtRingBufFlush(g_tIspMidHandler.hProcFrameQueue);
    }

    IspMidWorkFlush(&pChData->tIspMidWorkQ);

    if (u32OpenCnt == 0)
        IspDriverThreadWqFlush();

    return 0;
}

int CameraIsp_WorkQueueDeInit(IspMidChData_t *pChData, u32 u32OpenCnt)
{
    if (!pChData)
        return -1;

    IspMidWorkDestroy(&pChData->tIspMidWorkQ);

    return 0;
}

int CameraIsp_Sync3AInit(u32 nCh, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    CameraChGroup_e CVar1;
    IspMidHandle_t *pIVar2;
    int iVar3;

    CVar1 = pOpenAttr->eChGroupID;
    pChData->eChGroupID = CVar1;
    pChData->eChSync3AType = pOpenAttr->eChSync3AType;
    if (CVar1 != E_CAMERA_GROUP_NONE)
    {
        iVar3 = 0;
        g_tIspMidHandler.u32GroupNum[CVar1 - E_CAMERA_GROUP_ID0] = g_tIspMidHandler.u32GroupNum[CVar1 - E_CAMERA_GROUP_ID0] + 1;
        pIVar2 = &g_tIspMidHandler;
        do
        {
            iVar3 = iVar3 + 1;
            memset(pIVar2->tFrameStatsInfo[0].tStatisticsBuf + nCh,0,0x20);
            pIVar2->tFrameStatsInfo[0].u32StatsBufReady[nCh] = 0;
            pIVar2->tFrameStatsInfo[0].u32ChSyncNum = 0;
            pIVar2 = (IspMidHandle_t *)((pIVar2->tSensorWorkQ).tLock.nPriv + 9);
        } while (iVar3 != 6);
    }
    return 0;
}

int CameraIsp_Sync3ADeinit(u32 nCh, IspMidChData_t *pChData)
{
    IspMidHandle_t *pIVar1;
    CameraChGroup_e CVar2;
    int iVar3;

    CVar2 = pChData->eChGroupID;
    if (CVar2 != E_CAMERA_GROUP_NONE)
    {
        if (g_tIspMidHandler.u32GroupNum[CVar2 - E_CAMERA_GROUP_ID0] != 0)
        {
            g_tIspMidHandler.u32GroupNum[CVar2 - E_CAMERA_GROUP_ID0] = g_tIspMidHandler.u32GroupNum[CVar2 - E_CAMERA_GROUP_ID0] - 1;
        }
        iVar3 = 0;
        pIVar1 = &g_tIspMidHandler;
        do
        {
            iVar3 = iVar3 + 1;
            pIVar1->tFrameStatsInfo[0].u32StatsBufReady[nCh] = 0;
            pIVar1->tFrameStatsInfo[0].u32ChSyncNum = 0;
            pIVar1 = (IspMidHandle_t *)((pIVar1->tSensorWorkQ).tLock.nPriv + 9);
        } while (iVar3 != 6);
    }
    return 0;
}

int CameraIsp_HdrDivideModeInit(u32 nCh, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    pChData->bHdrDivModeEn = pOpenAttr->bHdrDivModeEn;
    pChData->eHdrDivFrameType = pOpenAttr->eHdrDivFrameType;
    return 0;
}

int CameraIsp_HdrDivideModeDeinit(u32 nCh, IspMidChData_t *pChData)
{
    return 0;
}

int CameraIsp_InitChannelFmt(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    CameraPixelFormat_e CVar1;
    u32 uVar2;
    u32 uVar3;
    SensorBayerID_e SVar4;
    SensorDataPrec_e SVar5;
    SensorBayerID_e _eIspOpenAttrBayerIdToSensorBayerId[12];

    if ((pOpenAttr == NULL) || (pChData == NULL))
    {
        return -1;
    }
    *(u32 *)&pChData->nFrameCount = 0;
    *(u32 *)((int)&pChData->nFrameCount + 4) = 0;
    (pChData->tDbgInfo).nCount = 0;
    uVar2 = g_tIspMidHandler.nCtrlFlag[pOpenAttr->nSerialCh];
    if ((int)uVar2 < 0)
    {
        g_tIspMidHandler.nCtrlFlag[pOpenAttr->nSerialCh] = uVar2 & 0x7fffffff;
        uVar3 = pOpenAttr->nSerialCh;
    }
    else
    {
        uVar3 = 0x7f;
    }
    if ((int)uVar2 < 0)
    {
        uVar3 = g_tIspMidHandler.nCtrlFlag[uVar3];
    }
    if ((u32)(pOpenAttr->ePixelFmt + ~eCameraPixelFormat_Bayer16BPP) < 2)
    {
        uVar3 = 0;
    }
    pChData->nCtrlFlag = uVar3;
    if ((pChData->tSrInfo).nAEShutterDelay == 0)
    {
        pChData->nCtrlFlag = uVar3 & 0xffffffef;
    }
    if (3 < pChData->nSensorID)
    {
        pChData->nCtrlFlag = pChData->nCtrlFlag & 0xffffff8f;
    }
    pChData->eRunningMode = pOpenAttr->eMode;
    pChData->n3DnrLevel = pOpenAttr->n3DNRLevel;
    (pChData->tSrInfo).nWidth = pOpenAttr->nCropWidth;
    (pChData->tSrInfo).nHeight = pOpenAttr->nCropHeight;
    (pChData->tSrInfo).nMaxFps = 0x1e;
    (pChData->tSrInfo).nMinFps = 5;
    _eIspOpenAttrBayerIdToSensorBayerId[0] = SENSOR_BAYER_RG;
    _eIspOpenAttrBayerIdToSensorBayerId[1] = SENSOR_BAYER_GR;
    _eIspOpenAttrBayerIdToSensorBayerId[2] = SENSOR_BAYER_BG;
    _eIspOpenAttrBayerIdToSensorBayerId[3] = SENSOR_BAYER_GB;
    _eIspOpenAttrBayerIdToSensorBayerId[4] = SENSOR_BAYER_BG;
    _eIspOpenAttrBayerIdToSensorBayerId[5] = SENSOR_BAYER_GB;
    _eIspOpenAttrBayerIdToSensorBayerId[6] = SENSOR_BAYER_BG;
    _eIspOpenAttrBayerIdToSensorBayerId[7] = SENSOR_BAYER_GB;
    _eIspOpenAttrBayerIdToSensorBayerId[8] = SENSOR_BAYER_GR;
    _eIspOpenAttrBayerIdToSensorBayerId[9] = SENSOR_BAYER_RG;
    _eIspOpenAttrBayerIdToSensorBayerId[10] = SENSOR_BAYER_GR;
    _eIspOpenAttrBayerIdToSensorBayerId[0xb] = SENSOR_BAYER_RG;
    if (pOpenAttr->eBayerID == eCamerBayerID_Invalid)
    {
        SVar4 = SENSOR_BAYER_RG;
    }
    else
    {
        SVar4 = _eIspOpenAttrBayerIdToSensorBayerId[pOpenAttr->eBayerID];
    }
    (pChData->tSrInfo).eBayerID = SVar4;
    CVar1 = pOpenAttr->ePixelFmt;
    switch(CVar1)
    {
        case eCameraPixelFormat_Bayer8BPP:
        (pChData->tSrInfo).eDataPrec = SENSOR_FMT_RGB_BAYER8;
        return CVar1;
        case eCameraPixelFormat_Bayer10BPP:
        SVar5 = SENSOR_FMT_RGB_BAYER10;
        break;
        case eCameraPixelFormat_Bayer12BPP:
        case eCameraPixelFormat_BayerFbc12:
        SVar5 = SENSOR_FMT_RGB_BAYER12;
        break;
        case eCameraPixelFormat_Bayer16BPP:
        SVar5 = SENSOR_FMT_RGB_BAYER16;
        break;
        default:
        goto LAB_0003e30e;
    }
    (pChData->tSrInfo).eDataPrec = SVar5;
LAB_0003e30e:
    return 0;
}

int CameraIsp_InitIspAttribute(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    u32 idx;

    if (!pOpenAttr || !pChData || !ptIspAttr)
        return -1;

    memset(ptIspAttr, 0, sizeof(IspInOutAttr_t));

    {
        typedef struct
        {
            SEN_BAYER eBayer;
            SEN_RGBIR eRgbIr;
        } tTableForBayer_RgbIr;

        tTableForBayer_RgbIr _tIspOpenAttrBayerIdToIspAttrId[] =
        {
            {BAYER_RG, RGBIR_NONE},
            {BAYER_GR, RGBIR_NONE},
            {BAYER_BG, RGBIR_NONE},
            {BAYER_GB, RGBIR_NONE},
            {BAYER_BG, RGBIR_R0},
            {BAYER_GB, RGBIR_G0},
            {BAYER_BG, RGBIR_B0},
            {BAYER_GB, RGBIR_G1},
            {BAYER_GR, RGBIR_G2},
            {BAYER_RG, RGBIR_I0},
            {BAYER_GR, RGBIR_G3},
            {BAYER_RG, RGBIR_I1},
        };

        if (pOpenAttr->eBayerID == eCamerBayerID_Invalid)
        {
            ptIspAttr->eSnrRgbIrId = RGBIR_NONE;
        }
        else
        {
            ptIspAttr->eSnrBayerID = _tIspOpenAttrBayerIdToIspAttrId[pOpenAttr->eBayerID].eBayer;
            ptIspAttr->eSnrRgbIrId = _tIspOpenAttrBayerIdToIspAttrId[pOpenAttr->eBayerID].eRgbIr;
        }
    }

    switch (pOpenAttr->eYuvOrder)
    {
    case E_CAMERA_YUV422_YUYV:
    case E_CAMERA_YUV422_YVYU:
        ptIspAttr->eYuvOrder = YUV422_YC;
        break;
    default:
        break;
    }

    ptIspAttr->eMode = (IspInOutMode_e)pOpenAttr->eMode;

    ptIspAttr->eHdrType = (IspHDRType_e)pOpenAttr->eHdrType;

    switch (pOpenAttr->ePixelFmt)
    {
    case eCameraPixelFormat_Bayer10BPP:
        ptIspAttr->eIspDataPrecision = ISP_DATAPRECISION_10;
        break;
    case eCameraPixelFormat_Bayer12BPP:
        ptIspAttr->eIspDataPrecision = ISP_DATAPRECISION_12;
        break;
    case eCameraPixelFormat_Bayer16BPP:
    case eCameraPixelFormat_YUYV:
    case eCameraPixelFormat_NV12:
        ptIspAttr->eIspDataPrecision = ISP_DATAPRECISION_16;
        break;
    case eCameraPixelFormat_BayerFbc12:
        ptIspAttr->eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
        break;
    default:
        break;
    }

    if ((pOpenAttr->eRotationType == E_CAMERA_ROTATION_90) || (pOpenAttr->eRotationType == E_CAMERA_ROTATION_270) || (pOpenAttr->eRotationType == E_CAMERA_ROTATION_90_MIRROR) || (pOpenAttr->eRotationType == E_CAMERA_ROTATION_270_MIRROR))
    {
        if (IspMid_IsPost3DNR(pOpenAttr->eMode, pOpenAttr->eHdrType))
        {
            ptIspAttr->tCrop.x = pOpenAttr->nCropX;
            ptIspAttr->tCrop.y = pOpenAttr->nCropY;
            ptIspAttr->tCrop.w = pOpenAttr->nCropWidth;
            ptIspAttr->tCrop.h = pOpenAttr->nCropHeight;
        }
        else
        {
            ptIspAttr->tCrop.x = pOpenAttr->nCropY;
            ptIspAttr->tCrop.y = pOpenAttr->nCropX;
            ptIspAttr->tCrop.w = pOpenAttr->nCropHeight;
            ptIspAttr->tCrop.h = pOpenAttr->nCropWidth;
        }

        ptIspAttr->u16IQWidth = pOpenAttr->nCropHeight;
        ptIspAttr->u16IQHeight = pOpenAttr->nCropWidth;
    }
    else
    {
        ptIspAttr->tCrop.x = pOpenAttr->nCropX;
        ptIspAttr->tCrop.y = pOpenAttr->nCropY;
        ptIspAttr->tCrop.w = pOpenAttr->nCropWidth;
        ptIspAttr->tCrop.h = pOpenAttr->nCropHeight;

        ptIspAttr->u16IQWidth = pOpenAttr->nCropWidth;
        ptIspAttr->u16IQHeight = pOpenAttr->nCropHeight;
    }

    ptIspAttr->tAeWinCrop = ptIspAttr->tCrop;
    ptIspAttr->tAwbWinCrop = ptIspAttr->tCrop;

    ptIspAttr->u16InWidth = pChData->tSrInfo.nWidth;
    ptIspAttr->u16InHeight = pChData->tSrInfo.nHeight;
    ptIspAttr->eIspRotType = (IspRotationType_e)pOpenAttr->eRotationType;

    ptIspAttr->bIsFrameMode = IspMid_IsFrameMode(pOpenAttr->eMode);
    ptIspAttr->bIsEnableHdrPipe = IspMid_IsEnableHdrPipe(pOpenAttr->eMode);
    ptIspAttr->bIsPost3DNR = IspMid_IsPost3DNR(pOpenAttr->eMode, pOpenAttr->eHdrType);
    ptIspAttr->bIsDomainYUV = IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL);
    ptIspAttr->bForceIspSclAckEnable = pOpenAttr->u8ForceIspSclAckEnable;
    ptIspAttr->bGamma16to12Enable = IspMid_IsGamma16to12Enable(pOpenAttr->eMode, pOpenAttr->eHdrType, pOpenAttr->ePixelFmt);
    ptIspAttr->bAeEnable = (pChData->nCtrlFlag >> 4) & 0x1;
    ptIspAttr->bAwbEnable = (pChData->nCtrlFlag >> 5) & 0x1;

    ISPMID_INFO("In (w, h) = (%d, %d), Crop (%d, %d), ROT = %d\n", ptIspAttr->u16InWidth, ptIspAttr->u16InHeight, ptIspAttr->tCrop.w, ptIspAttr->tCrop.h, ptIspAttr->eIspRotType);

    ptIspAttr->tAeWin.u2BlkSize_x = 0;
    ptIspAttr->tAeWin.u2BlkSize_y = 0;
    ptIspAttr->tAeWin.u2BlkNum_x = 32;
    ptIspAttr->tAeWin.u2BlkNum_y = 32;
    ptIspAttr->tAeWin.u2BlkOfst_h = 0;
    ptIspAttr->tAeWin.u2BlkOfst_v = 0;

    ptIspAttr->tAwbWin.u2BlkNum_x = 128;
    ptIspAttr->tAwbWin.u2BlkNum_y = 90;
    ptIspAttr->tAwbWin.u2BlkVaild_x = 0;
    ptIspAttr->tAwbWin.u2BlkVaild_y = 0;
    ptIspAttr->tAwbWin.u2BlkValidLowLux_x = 0;
    ptIspAttr->tAwbWin.u2BlkValidLowLux_y = 0;
    ptIspAttr->tAwbWin.AccEnhanceRatio = 0;

    memset(&ptIspAttr->tAfWin, 0, sizeof(IspAfWin_t));

    ptIspAttr->tAfWin.u16VerticalBlockNum = 1;
    for (idx = 0; idx < 16; idx++)
    {
        ptIspAttr->tAfWin.AfSubWin[idx].x_start = (idx % 4) * 256;
        ptIspAttr->tAfWin.AfSubWin[idx].x_end = ptIspAttr->tAfWin.AfSubWin[idx].x_start + 255;
        ptIspAttr->tAfWin.AfSubWin[idx].y_start = (idx / 4) * 256;
        ptIspAttr->tAfWin.AfSubWin[idx].y_end = ptIspAttr->tAfWin.AfSubWin[idx].y_start + 255;
    }

    memset(&ptIspAttr->tAfFilterAttr, 0, sizeof(ptIspAttr->tAfFilterAttr));
    memset(&ptIspAttr->tAfFilterSq, 0, sizeof(ptIspAttr->tAfFilterSq));
    ptIspAttr->tAfYParam.r = 0;
    ptIspAttr->tAfYParam.g = 0;
    ptIspAttr->tAfYParam.b = 0;

    if (ptIspAttr->bIsEnableHdrPipe)
        ptIspAttr->u8AfSource = 6;
    else
        ptIspAttr->u8AfSource = 2;

    memcpy(&pChData->tIspAttr, ptIspAttr, sizeof(IspInOutAttr_t));

    return 0;
}

int CameraIsp_HdrPipeAllocateBuffer(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    u8 uVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 local_24;
    u32 uStack_20;
    u32 local_1c;

    local_24 = 0;
    uStack_20 = 0;
    local_1c = 0;
    if (((pOpenAttr == NULL) || (pChData == NULL)) || (ptIspAttr == NULL))
    {
LAB_0003e59c:
        iVar2 = -1;
    }
    else
    {
        uVar4 = (ptIspAttr->tCrop).h;
        if (gnHdrRingDivider != 0)
        {
            uVar4 = ((u32)(uVar4 + (gnHdrRingDivider - 1)) / (u32)(gnHdrRingDivider));
        }
        g_tIspMidHandler.nP1HdrRingHeight = uVar4;
        ISPMID_DBG("HDR Ring Div = %d\n",gnHdrRingDivider);
        if (((nPipe == 0) && (uVar1 = IspMid_IsFrameMode(pOpenAttr->eMode), uVar1 == 0)) && (uVar1 = IspMid_IsEnableHdrPipe(pOpenAttr->eMode), uVar1 != 0))
        {
            switch(ptIspAttr->eIspDataPrecision)
            {
                case ISP_DATAPRECISION_8:
                case ISP_DATAPRECISION_10:
                case ISP_DATAPRECISION_12:
                uVar5 = uVar4 * ((ptIspAttr->tCrop).w + 0xf & 0xfffffff0);
                break;
                case ISP_DATAPRECISION_16:
                uVar5 = uVar4 * ((ptIspAttr->tCrop).w + 7 >> 3) * 0x10;
                break;
                default:
                uVar5 = IspLogGetEn();
                if (uVar5 & 0x2)
                {
                    CamOsPrintf("[%s] data precision error!! fmt: %d\n","CameraIsp_HdrPipeAllocateBuffer", ptIspAttr->eIspDataPrecision);
                }
                goto LAB_0003e59c;
            }
            g_tIspMidHandler.tP1Buf.nPitch = ((u32)(uVar5) / (u32)(uVar4));
            g_tIspMidHandler.tP1Buf.nWidth = (ptIspAttr->tCrop).w;
            g_tIspMidHandler.tP1Buf.nHeight = (ptIspAttr->tCrop).h;
            uVar6 = pOpenAttr->nHdrBufAddrByMI;
            if (uVar6 == 0)
            {
                iVar2 = CameraAllocDmaBuffer (pOpenAttr->ptMemAlloc,"HDR_BUF",uVar5,&local_24,&uStack_20,&local_1c,0 );
                if (iVar2 != 0)
                {
                    memset(&g_tIspMidHandler.tP1Buf,0,0x1c);
                    uVar5 = IspLogGetEn();
                    if (uVar5 & 0x2)
                    {
                        CamOsPrintf("[%s] Fail to allocate HDR buffer!!!!!\n","CameraIsp_HdrPipeAllocateBuffer") ;
                    }
                    goto LAB_0003e59c;
                }
                g_tIspMidHandler.tP1Buf.nVirt = uStack_20;
                g_tIspMidHandler.tP1Buf.nPhysAddr = local_24;
                g_tIspMidHandler.tP1Buf.nMiuAddr = local_1c;
                g_tIspMidHandler.tP1Buf.nBufSize = uVar5;
            }
            else
            {
                g_tIspMidHandler.tP1Buf.nVirt = 0;
                g_tIspMidHandler.tP1Buf.nPhysAddr = uVar6;
                g_tIspMidHandler.tP1Buf.nMiuAddr = uVar6;
            }
            uVar3 = IspLogGetEn();
            if (uVar3 & 0x8)
            {
                CamOsPrintf("[%s] BufSize = 0x%x, Addr = 0x%x\n","CameraIsp_HdrPipeAllocateBuffer",uVar5, g_tIspMidHandler.tP1Buf.nMiuAddr);
            }
        }
        iVar2 = 0;
    }
    return iVar2;
}

int CameraIsp_HdrPipeReleaseBuffer(u32 nPipe, IspMidChData_t *pChData)
{
    u8 uVar1;

    if (((nPipe == 0) && (uVar1 = IspMid_IsFrameMode(pChData->eRunningMode), uVar1 == 0)) && (uVar1 = IspMid_IsEnableHdrPipe(pChData->eRunningMode), uVar1 != 0))
    {
        if ((g_tIspMidHandler.tP1Buf.nMiuAddr != 0) && (g_tIspMidHandler.tP1Buf.nVirt != 0))
        {
            CameraFreeDmaBuffer(g_tIspMidHandler.tP1Buf.nMiuAddr,g_tIspMidHandler.tP1Buf.nVirt, g_tIspMidHandler.tP1Buf.nBufSize);
        }
        memset(&g_tIspMidHandler.tP1Buf,0,0x1c);
    }
    return 0;
}

int CameraIsp_HdrPipeInit(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    u32 uVar2;
    char *pcVar3;
    CameraRawStoreCfg_t tRawStoreCfg;

    handle = DrvIsp_GetHandle();
    if (((pOpenAttr == NULL) || (pChData == NULL)) || (ptIspAttr == NULL))
    {
        return -1;
    }
    if (nPipe != 0)
    {
        return 0;
    }
    uVar1 = IspMid_IsFrameMode(pOpenAttr->eMode);
    if (uVar1 != 0)
    {
        return 0;
    }
    uVar1 = IspMid_IsEnableHdrPipe(pOpenAttr->eMode);
    if (uVar1 == 0)
    {
        DrvIsp_RawStorePipeDisable(handle,0);
        DrvIsp_RawFetchPipeDisable(handle,0);
        return 0;
    }
    if ((g_tIspMidHandler.tP1Buf.nWidth < (ptIspAttr->tCrop).w) || (g_tIspMidHandler.tP1Buf.nHeight < (ptIspAttr->tCrop).h))
    {
        uVar2 = IspLogGetEn();
        if (!(uVar2 & 0x1))
        {
            return -1;
        }
        CamOsPrintf("%s,line:%d error!","CameraIsp_HdrPipeInit",0x1974);
        return -1;
    }
    uVar2 = IspLogGetEn();
    if (uVar2 & 0x8)
    {
        CamOsPrintf("HDR_P1 (w,h) = (%d, %d), Depth = %d\n",g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight,ptIspAttr->eIspDataPrecision);
    }
    DrvIsp_DMA_WdmaFifoConfig(handle,1);
    memset(&tRawStoreCfg,0,0x48);
    switch(ptIspAttr->eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
        uVar2 = IspLogGetEn();
        if ((uVar2 & 0x8) == 0) break;
        pcVar3 = "HDR 8-bits\n";
        goto LAB_0003e7ce;
        case ISP_DATAPRECISION_10:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x8)
        {
            pcVar3 = "HDR 10-bits\n";
            goto LAB_0003e7ce;
        }
        break;
        case ISP_DATAPRECISION_12:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x8)
        {
            pcVar3 = "HDR 12-bits\n";
            goto LAB_0003e7ce;
        }
        break;
        default:
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x2)
        {
            CamOsPrintf("[%s] data precision error!! fmt: %d\n","CameraIsp_HdrPipeInit", ptIspAttr->eIspDataPrecision);
        }
        case ISP_DATAPRECISION_16:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x8)
        {
            pcVar3 = "HDR 16-bits\n";
LAB_0003e7ce:
            CamOsPrintf(pcVar3);
        }
        break;
        case ISP_DATAPRECISION_FBC_12:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_BayerFbc12;
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x8)
        {
            pcVar3 = "HDR FBC12\n";
            goto LAB_0003e7ce;
        }
    }
    tRawStoreCfg.eIspDataPrecision = ptIspAttr->eIspDataPrecision;
    tRawStoreCfg.nIsRawStoreAutoMode = 1;
    tRawStoreCfg.nIsRawStoreRingMode = 1;
    tRawStoreCfg.eBayerID = ptIspAttr->eSnrBayerID;
    tRawStoreCfg.nWidth = g_tIspMidHandler.tP1Buf.nWidth;
    tRawStoreCfg.nHeight = g_tIspMidHandler.tP1Buf.nHeight;
    tRawStoreCfg.nPitch[0] = g_tIspMidHandler.tP1Buf.nPitch;
    tRawStoreCfg.nPhysAddr[0] = g_tIspMidHandler.tP1Buf.nMiuAddr;
    CameraIsp_RawStoreConfig(eRawStoreNode_P1HEAD,&tRawStoreCfg);
    memset(&tRawStoreCfg,0,0x2c);
    switch(ptIspAttr->eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
        uVar2 = IspLogGetEn();
        if ((uVar2 & 0x8) == 0) goto LAB_0003e878;
        pcVar3 = "HDR 8-bits\n";
        break;
        case ISP_DATAPRECISION_10:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
        uVar2 = IspLogGetEn();
        if ((uVar2 & 0x8) == 0) goto LAB_0003e878;
        pcVar3 = "HDR 10-bits\n";
        break;
        case ISP_DATAPRECISION_16:
        goto LAB_0003e8d2;
        case ISP_DATAPRECISION_12:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
        uVar2 = IspLogGetEn();
        if ((uVar2 & 0x8) == 0) goto LAB_0003e878;
        pcVar3 = "HDR 12-bits\n";
        break;
        default:
        uVar2 = IspLogGetEn();
        if (uVar2 & 0x2)
        {
            CamOsPrintf("[%s] data precision error!! fmt: %d\n","CameraIsp_HdrPipeInit", ptIspAttr->eIspDataPrecision);
        }
LAB_0003e8d2:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
        uVar2 = IspLogGetEn();
        if ((uVar2 & 0x8) == 0) goto LAB_0003e878;
        pcVar3 = "HDR 16-bits\n";
        break;
        case ISP_DATAPRECISION_FBC_12:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_BayerFbc12;
        uVar2 = IspLogGetEn();
        if ((uVar2 & 0x8) == 0) goto LAB_0003e878;
        pcVar3 = "HDR FBC12\n";
    }
    CamOsPrintf(pcVar3);
LAB_0003e878:
    tRawStoreCfg.eBayerID = ptIspAttr->eSnrBayerID;
    tRawStoreCfg.nHeight = 0;
    tRawStoreCfg.nIsRawStoreAutoMode = 1;
    tRawStoreCfg.nIsRawStoreRingMode = 1;
    tRawStoreCfg.nPitch[1] = g_tIspMidHandler.tP1Buf.nWidth;
    tRawStoreCfg.nWidth = g_tIspMidHandler.tP1Buf.nHeight;
    tRawStoreCfg.nPitch[0] = g_tIspMidHandler.tP1Buf.nPitch;
    tRawStoreCfg.nPhysAddr[1] = g_tIspMidHandler.tP1Buf.nMiuAddr;
    tRawStoreCfg.eIspDataPrecision = ptIspAttr->eHdrType;
    CameraIsp_RawFetchConfig(eRawFetchNode_P1HEAD,(CameraRawFetchCfg_t *)&tRawStoreCfg);
    return 0;
}

int CameraIsp_HdrPipeDeInit(u32 nPipe, IspMidChData_t *pChData)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;

    handle = DrvIsp_GetHandle();
    if ((pChData == NULL) || (handle == (ISP_DRV_HANDLE)0x0))
    {
        return -1;
    }
    uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
    if (uVar1 == 0)
    {
        if (nPipe != 0)
        {
            return 0;
        }
        uVar1 = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
        if (uVar1 == 0)
        {
            return 0;
        }
        DrvIsp_RawStorePipeDisable(handle,1);
        DrvIsp_RawFetchPipeDisable(handle,1);
        DrvIsp_DMA_CompressEnable(handle,0);
        DrvIsp_DMA_FbcEnable(handle,1,0);
        DrvIsp_DMA_FbdEnable(handle,1,0);
        DrvIsp_DMA_WdmaFifoConfig(handle,0);
        DrvIsp_HDREnable(handle,0);
        DrvIsp_DMA_RingBufferEnable(handle,1,0);
        DrvIsp_WdmaSetFrameIndexMode(handle,1,0);
        DrvIsp_RdmaSetFrameIndexMode(handle,1,0);
    }
    else
    {
        if (nPipe == 0)
        {
            uVar1 = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
            if (uVar1 != 0)
            {
                DrvIsp_RawFetchPipeDisable(handle,0);
                DrvIsp_RawFetchPipeDisable(handle,1);
                DrvIsp_DMA_FbdEnable(handle,0,0);
                DrvIsp_DMA_FbdEnable(handle,1,0);
                DrvIsp_HDREnable(handle,0);
                DrvIsp_DMA_RingBufferEnable(handle,1,0);
                return 0;
            }
            DrvIsp_RawFetchPipeDisable(handle,0);
        }
        else
        {
            DrvIsp_RawFetchPipeDisable(handle,0);
        }
        DrvIsp_DMA_FbdEnable(handle,0,0);
    }
    return 0;
}

static int CameraIsp_RawFetchConfig(CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    MS_BOOL bEn;
    u32 raw_addr;
    bool bVar2;
    IspRdmaCfg_t tIspRawFetchCfg;

    handle = DrvIsp_GetHandle();
    memset(&tIspRawFetchCfg,0,0x3c);
    if (((handle == (ISP_DRV_HANDLE)0x0) || (ptRawFetchCfg == NULL)) || ((eRawFetchNode != eRawFetchNode_P0HEAD && (eRawFetchNode != eRawFetchNode_P1HEAD))))
    {
        return -1;
    }
    switch(ptRawFetchCfg->ePixelFmt)
    {
        case eCameraPixelFormat_Bayer8BPP:
        break;
        case eCameraPixelFormat_Bayer10BPP:
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_10;
        goto LAB_0003b676;
        case eCameraPixelFormat_Bayer12BPP:
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_12;
        break;
        default:
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
        break;
        case eCameraPixelFormat_YUYV:
        case eCameraPixelFormat_NV12:
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
        goto LAB_0003b68a;
        case eCameraPixelFormat_BayerFbc12:
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
    }
LAB_0003b676:
    tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
LAB_0003b68a:
    if (((ptRawFetchCfg->nIsRawFetchRingMode == 0) || (ptRawFetchCfg->nIsRawFetchAutoMode == 0)) || ((tIspRawFetchCfg.eIspDataPrecision & ~ISP_DATAPRECISION_16) != ISP_DATAPRECISION_10))
    {
        if (tIspRawFetchCfg.eIspDataPrecision != ISP_DATAPRECISION_FBC_12)
        {
            bEn = 0;
            goto LAB_0003b6b0;
        }
    }
    else
    {
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
    }
    DrvIsp_DMA_FbdFrameWidth(handle,eRawFetchNode,ptRawFetchCfg->nWidth);
    bEn = 1;
LAB_0003b6b0:
    DrvIsp_DMA_FbdEnable(handle,eRawFetchNode,bEn);
    tIspRawFetchCfg.eBayerId = ptRawFetchCfg->eBayerID;
    if (((tIspRawFetchCfg.eBayerId != BAYER_GR) && (tIspRawFetchCfg.eBayerId != BAYER_BG)) && (tIspRawFetchCfg.eBayerId != BAYER_RG))
    {
        tIspRawFetchCfg.eBayerId = BAYER_GB;
    }
    tIspRawFetchCfg.eYuvOrder = (YUV_ORDER)((ptRawFetchCfg->eYuvOrder & ~E_CAMERA_YUV422_YVYU) == E_CAMERA_YUV422_YUYV);
    tIspRawFetchCfg.tPipeExtCfg.nWdmaGenVsyncLineToRdma = 4;
    bVar2 = ptRawFetchCfg->eHdrType != eCameraHDRType_VC;
    tIspRawFetchCfg.tPipeExtCfg.nRdmaAutoTriggerModeSelect = (u32)!bVar2;
    tIspRawFetchCfg.tPipeExtCfg.nRdmaVsyncFromLineOrExt = (u32)bVar2;
    DrvIsp_RDMA_GetMiuReqParam(&tIspRawFetchCfg.u8MiuReqThrd,&tIspRawFetchCfg.u8MiuReqMax);
    if (((ptRawFetchCfg->nPitch != 0) && (ptRawFetchCfg->nWidth != 0)) && (ptRawFetchCfg->nHeight != 0))
    {
        tIspRawFetchCfg.u32StartX = ptRawFetchCfg->nStartX;
        tIspRawFetchCfg.nIsHeadTail = 1;
        tIspRawFetchCfg.nIsRawFetchAutoMode = ptRawFetchCfg->nIsRawFetchAutoMode;
        tIspRawFetchCfg.nIsRawFetchRingMode = ptRawFetchCfg->nIsRawFetchRingMode;
        tIspRawFetchCfg.u32Width = ptRawFetchCfg->nWidth;
        tIspRawFetchCfg.u32Height = ptRawFetchCfg->nHeight;
        tIspRawFetchCfg.u32Pitch = ptRawFetchCfg->nPitch;
        DrvIsp_RawFetchPipeConfig(handle,eRawFetchNode,&tIspRawFetchCfg);
    }
    if (ptRawFetchCfg->nPhysAddr != 0)
    {
        raw_addr = ptRawFetchCfg->nPhysAddr + 0xf & 0x7ffffff0;
        uVar1 = GetMiuSelBoundry();
        DrvIsp_RdmaMiuSel(handle,eRawFetchNode,(u16)(uVar1 <= raw_addr));
        if (ptRawFetchCfg->nIsRawFetchRingMode == 0)
        {
            DrvIsp_RdmaSetFrameIndexMode(handle,eRawFetchNode,0);
            DrvIsp_RawFetchPipeUpdateAddr(handle,eRawFetchNode,raw_addr);
        }
        else
        {
            DrvIsp_RdmaSetFrameIndexMode(handle,eRawFetchNode,1);
            DrvIsp_RdmaUpdateBaseAddrEx(handle,eRawFetchNode,raw_addr,0);
            DrvIsp_RdmaUpdateBaseAddrEx(handle,eRawFetchNode,raw_addr,1);
        }
    }
    return 0;
}

int CameraRawFetch(u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    int ret;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
    if (g_tIspMidHandler.nCmdQBufMode && pCmdqIF)
    {
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
        ret = CameraIsp_RawFetchConfig(eRawFetchNode, ptRawFetchCfg);
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
    }
    else
    {
        if (!pCmdqIF)
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
        ret = CameraIsp_RawFetchConfig(eRawFetchNode, ptRawFetchCfg);
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return ret;
}

int CameraRawFetchTrigger(u32 nSerialCh, CameraRawFetchNode_e eNode)
{
    struct MHAL_CMDQ_CmdqInterface_s *pCmdqIF;
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    CameraMode_e eMode;
    IspMidChData_t *pIVar2;

    handle = DrvIsp_GetHandle();
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    if (((handle == (ISP_DRV_HANDLE)0x0) || (pIVar2 = g_tIspMidHandler.pChData[nSerialCh], pIVar2 == NULL)) || (pIVar2->bChEnabled == 0))
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return -1;
    }
    if ((eNode != eRawFetchNode_P0HEAD) && (eNode != eRawFetchNode_P1HEAD))
    {
        return -1;
    }
    CameraIsp_MaskIspInput(pIVar2->eRunningMode,eNode,0);
    pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
    if (g_tIspMidHandler.nCmdQBufMode == 0)
    {
        if (g_tIspMidHandler.pCurMhalCmdQ != NULL)
        {
            (*(g_tIspMidHandler.pCurMhalCmdQ)->MHAL_CMDQ_CmdqPollRegBits) (g_tIspMidHandler.pCurMhalCmdQ,0x1302f4,0x5a5a,0xffff,1);
            DrvIsp_RawFetchPipeTrigger(handle,eNode);
            uVar1 = IspMid_IsEnableHdrPipe(pIVar2->eRunningMode);
            if (uVar1 == 0)
            {
                if (eNode != eRawFetchNode_P0HEAD) goto LAB_000403cc;
            }
            else if ((uVar1 != 1) || (eNode != eRawFetchNode_P1HEAD)) goto LAB_000403cc;
            DrvIsp_SetRdmaFenceID(handle,ISP_DMA_PIPE1,(u16)nSerialCh | 0x4000);
            DrvIsp_ClrCmdqIrq(handle,1);
            CameraIspAddCmdqWaitEventCmd(pCmdqIF,E_ISP_CMDQ_IRQ_IDLE);
            DrvIsp_ClrCmdqIrq(handle,1);
            DrvIsp_SetRdmaFenceID(handle,ISP_DMA_PIPE0,(u16)g_tIspMidHandler.nRdmaFenceID);
            DrvIsp_SetRdmaFenceID(handle,ISP_DMA_PIPE1,(u16)nSerialCh);
            DrvIsp_ExtWdmaActDisable(handle,ISP_WDMA_ISP_OUT,0);
            CameraIsp_MaskIspInput(pIVar2->eRunningMode,0,1);
            eMode = pIVar2->eRunningMode;
            uVar1 = IspMid_IsEnableHdrPipe(eMode);
            if ((uVar1 == 1) && (eNode == eRawFetchNode_P1HEAD))
            {
                CameraIsp_MaskIspInput(eMode,1,1);
            }
            goto LAB_000403cc;
        }
    }
    else if (g_tIspMidHandler.pCurMhalCmdQ != NULL)
    {
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
        DrvIsp_RawFetchPipeTrigger(handle,eNode);
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        goto LAB_000403cc;
    }
    CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
    DrvIsp_RawFetchPipeTrigger(handle,eNode);
LAB_000403cc:
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    return 0;
}

static int CameraIsp_RawStoreConfig(CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    unsigned int nRawStoreCh;
    IspWdmaCfg_t tIspRawStoreCfg;

    memset(&tIspRawStoreCfg, 0, sizeof(IspWdmaCfg_t));

    if (!hIsp || !ptRawStoreCfg)
        return -1;

    switch (eRawStoreNode)
    {
    case eRawStoreNode_P0HEAD:
    case eRawStoreNode_P1HEAD:
        tIspRawStoreCfg.nIsHeadTail = 1;
        nRawStoreCh = eRawStoreNode;
        break;
    case eRawStoreNode_P0TAIL:
        nRawStoreCh = 0;
        break;
    case eRawStoreNode_P1TAIL:
        nRawStoreCh = 1;
        break;
    default:
        return -1;
    }

    switch (ptRawStoreCfg->ePixelFmt)
    {
    case eCameraPixelFormat_Bayer8BPP:
        ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_8;
        break;
    case eCameraPixelFormat_Bayer10BPP:
        ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_10;
        break;
    case eCameraPixelFormat_Bayer12BPP:
        ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_12;
        break;
    case eCameraPixelFormat_Bayer16BPP:
    case eCameraPixelFormat_YUYV:
    case eCameraPixelFormat_NV12:
    default:
        ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_16;
        break;
    case eCameraPixelFormat_BayerFbc12:
        ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
        break;
    }

    if (ptRawStoreCfg->nIsRawStoreRingMode && ptRawStoreCfg->nIsRawStoreAutoMode
        && ((ptRawStoreCfg->eIspDataPrecision == ISP_DATAPRECISION_10) || (ptRawStoreCfg->eIspDataPrecision == ISP_DATAPRECISION_12)))
    {
        ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
    }

    if (ptRawStoreCfg->eIspDataPrecision == ISP_DATAPRECISION_FBC_12)
    {
        DrvIsp_DMA_FbcEnable(hIsp, nRawStoreCh, 1);
        DrvIsp_DMA_CompressEnable(hIsp, 1);
    }
    else
    {
        DrvIsp_DMA_FbcEnable(hIsp, nRawStoreCh, 0);
    }

    DrvIsp_WDMA_GetMiuReqParam(eRawStoreNode, ptRawStoreCfg->nIsRawStoreRingMode, ptRawStoreCfg->nIsRawStoreAutoMode, &tIspRawStoreCfg.u8MiuReqThrd, &tIspRawStoreCfg.u8MiuReqMax);

    if (ptRawStoreCfg->nPitch[0] && ptRawStoreCfg->nWidth && ptRawStoreCfg->nHeight)
    {
        tIspRawStoreCfg.u32Width = ptRawStoreCfg->nWidth;
        tIspRawStoreCfg.u32Height = ptRawStoreCfg->nHeight;
        tIspRawStoreCfg.eIspDataPrecision = ptRawStoreCfg->eIspDataPrecision;
        tIspRawStoreCfg.nIsRawStoreAutoMode = ptRawStoreCfg->nIsRawStoreAutoMode;
        DrvIsp_RawStorePipeConfig(hIsp, nRawStoreCh, &tIspRawStoreCfg);
    }

    if (ptRawStoreCfg->nPhysAddr[0])
    {
        u32 u32TempMiuAddr = (ptRawStoreCfg->nPhysAddr[0] + 0xF) & 0x7FFFFFF0;

        DrvIsp_WdmaMiuSel(hIsp, nRawStoreCh, (u32TempMiuAddr >= GetMiuSelBoundry()) ? 1 : 0);

        if (ptRawStoreCfg->nIsRawStoreRingMode)
        {
            DrvIsp_WdmaSetFrameIndexMode(hIsp, nRawStoreCh, 1);

            DrvIsp_WdmaUpdateBaseAddrEx(hIsp, nRawStoreCh, u32TempMiuAddr, 0);
            DrvIsp_WdmaUpdateBaseAddrEx(hIsp, nRawStoreCh, u32TempMiuAddr, 1);

            DrvIsp_DMA_RingBufferSetSize(hIsp, nRawStoreCh, (ptRawStoreCfg->nHeight ? g_tIspMidHandler.nP1HdrRingHeight : g_tIspMidHandler.tP1Buf.nHeight) - 1);

            DrvIsp_DMA_RingBufferEnable(hIsp, nRawStoreCh, 1);
        }
        else
        {
            DrvIsp_WdmaSetFrameIndexMode(hIsp, nRawStoreCh, 0);

            DrvIsp_RawStorePipeUpdateAddr(hIsp, nRawStoreCh, u32TempMiuAddr);

            DrvIsp_DMA_RingBufferEnable(hIsp, nRawStoreCh, 0);
        }
    }

    return 0;
}

void CameraISP_ImageStoreLineCntHitProc(void *pData, void *pParam)
{
    IspMidChData_t *pChData = (IspMidChData_t *)pData;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 7143);
    }
    else
    {
        pChData->nIspImageStoreCounter++;
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

int CameraRawStore(u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    int ret;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;
    MS_BOOL bForceRiuEnable;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pChData = g_tIspMidHandler.pChData[nSerialCh];
    if (!hIsp || !pChData || !pChData->bChEnabled)
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return -1;
    }

    switch (eNode)
    {
    case eRawStoreNode_P0TAIL:
    case eRawStoreNode_ISPOUT:
    case eRawStoreNode_ISPOUT_BEFORE_YEE:
    case eRawStoreNode_RGBIR_IR_ONLY:
    case eRawStoreNode_ISPOUT_CROP:
    {
        ISP_EXT_WDMA_ATTR tIspExtWdmaAttr;

        memset(&tIspExtWdmaAttr, 0, sizeof(ISP_EXT_WDMA_ATTR));

        if (eNode == eRawStoreNode_RGBIR_IR_ONLY)
        {
            tIspExtWdmaAttr.width = ptRawStoreCfg->nWidth >> 1;
            tIspExtWdmaAttr.height = ptRawStoreCfg->nHeight >> 1;
        }
        else
        {
            tIspExtWdmaAttr.width = ptRawStoreCfg->nWidth;
            tIspExtWdmaAttr.height = ptRawStoreCfg->nHeight;
        }

        tIspExtWdmaAttr.nExtWdmaMiuAddr[0] = (ptRawStoreCfg->nPhysAddr[0] + 0xF) & 0x7FFFFFF0;
        tIspExtWdmaAttr.nExtWdmaMiuAddr[1] = (ptRawStoreCfg->nPhysAddr[1] + 0xF) & 0x7FFFFFF0;
        tIspExtWdmaAttr.nExtWdmaMiuPitch[0] = ptRawStoreCfg->nPitch[0];
        tIspExtWdmaAttr.nExtWdmaMiuPitch[1] = ptRawStoreCfg->nPitch[1];
        tIspExtWdmaAttr.u16DmaEn = ptRawStoreCfg->u16DmaEn;
        tIspExtWdmaAttr.eExtWdmaFmtDomainMode = (ISP_EXT_WDMA_FMT_DOMAIN_MODE)ptRawStoreCfg->eExtWdmaFmtDomainMode;
        tIspExtWdmaAttr.u16CropEn = ptRawStoreCfg->u16CropEn;
        tIspExtWdmaAttr.bStoreAutoMode = ptRawStoreCfg->nIsRawStoreAutoMode;

        if (tIspExtWdmaAttr.u16CropEn && ((ptRawStoreCfg->tExtWdmaCrop.width != ptRawStoreCfg->nWidth) || (ptRawStoreCfg->tExtWdmaCrop.height != ptRawStoreCfg->nHeight)))
        {
            ISPMID_DBG("[DMA420]Crop W/H(%u, %u) should be equal to WDMA W/H(%u, %u))\n", ptRawStoreCfg->tExtWdmaCrop.width, ptRawStoreCfg->tExtWdmaCrop.height, ptRawStoreCfg->nWidth, ptRawStoreCfg->nHeight);
            ptRawStoreCfg->tExtWdmaCrop.width = ptRawStoreCfg->nWidth;
            ptRawStoreCfg->tExtWdmaCrop.height = ptRawStoreCfg->nHeight;
        }

        memcpy(&tIspExtWdmaAttr.tExtWdmaCrop, &ptRawStoreCfg->tExtWdmaCrop, sizeof(ISP_WDMA_CROP_RANGE));

        if ((eNode == eRawStoreNode_ISPOUT) || (eNode == eRawStoreNode_ISPOUT_CROP))
            tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_ISP_OUT;
        else if (eNode == eRawStoreNode_ISPOUT_BEFORE_YEE)
            tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_ISPSWAPYC;
        else if (eNode == eRawStoreNode_P0TAIL)
            tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_SIF;
        else if (eNode == eRawStoreNode_RGBIR_IR_ONLY)
            tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_RGBIR_IN;
        else
            tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_ISP_OUT;

        if (g_ChipInfo.u32ChipRevision == 2)
        {
            DrvIsp_SetDebugFenceID(hIsp, 0, 1);
            tIspExtWdmaAttr.u16MiuReqThdY = 62;
            tIspExtWdmaAttr.u16MiuReqThdC = 31;
            tIspExtWdmaAttr.u16MiuReqMax = 62;
        }
        else
        {
            DrvIsp_SetDebugFenceID(hIsp, 0, 0);
            tIspExtWdmaAttr.u16MiuReqThdY = 4;
            tIspExtWdmaAttr.u16MiuReqThdC = 31;
            tIspExtWdmaAttr.u16MiuReqMax = 31;
        }

        ISPMID_INFO("ISP output wdma: Node = %d, W=%u , H=%u, BufAddr=(0x%x, 0x%x)\n", eNode, ptRawStoreCfg->nWidth, ptRawStoreCfg->nHeight, ptRawStoreCfg->nPhysAddr[0], ptRawStoreCfg->nPhysAddr[1]);

        bForceRiuEnable = (ptRawStoreCfg->ePixelFmt == eCameraPixelFormat_Bayer16BPP) ? 1 : 0;

        ISPMID_INFO("CmdqBufMode = %d, pCmdqIF = %p, ForceRIU = %d\n", g_tIspMidHandler.nCmdQBufMode, g_tIspMidHandler.pCurMhalCmdQ, bForceRiuEnable);

        pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
        if (g_tIspMidHandler.nCmdQBufMode && pCmdqIF && !bForceRiuEnable)
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);

            if (eNode == eRawStoreNode_ISPOUT)
                DrvIsp_PollCmdqIrq(hIsp, 0x10, 1000000000);

            ret = DrvIsp_ExtWdmaActConfig(hIsp, tIspExtWdmaAttr);

            if (eNode == eRawStoreNode_ISPOUT)
            {
                u16 u16CurFence;

                CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_DMA420_DONE);
                DrvIsp_ClrCmdqIrq(hIsp, 0x4);
                DrvIsp_MaskCmdqIrq(hIsp, 1, 0);

                DrvIsp_ExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 0);

                DrvIsp_SetDebugFenceID(hIsp, 3, ++gu16CmdIspDmaFenceId);
                u16CurFence = DrvIsp_GetDebugFenceID(hIsp, 3);
                ISPMID_INFO("[DMA]F1: (%u , %u), diff=%u\n", gu16CmdIspDmaFenceId, u16CurFence, gu16CmdIspDmaFenceId - u16CurFence);
            }

            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        else if (!g_tIspMidHandler.nCmdQBufMode && pCmdqIF && !bForceRiuEnable)
        {
            ret = DrvIsp_ExtWdmaActConfig(hIsp, tIspExtWdmaAttr);
        }
        else
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
            ret = DrvIsp_ExtWdmaActConfig(hIsp, tIspExtWdmaAttr);
            if (g_tIspMidHandler.nCmdQBufMode)
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        break;
    }
    case eRawStoreNode_P0HEAD:
    case eRawStoreNode_P1HEAD:
        ISPMID_DBG("ISP %d WDMA: W=%u , H=%u, Pitch=%u, Fmt=%d, BufAddr=0x%X\n", eNode, ptRawStoreCfg->nWidth, ptRawStoreCfg->nHeight, ptRawStoreCfg->nPitch[0], ptRawStoreCfg->ePixelFmt, ptRawStoreCfg->nPhysAddr[0]);
        ISPMID_DBG("CmdqBufMode = %d, pCmdqIF = %p\n", g_tIspMidHandler.nCmdQBufMode, g_tIspMidHandler.pCurMhalCmdQ);

        pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
        bForceRiuEnable = (ptRawStoreCfg->ePixelFmt == eCameraPixelFormat_Bayer16BPP) ? 1 : 0;
        if (g_tIspMidHandler.nCmdQBufMode && pCmdqIF && !bForceRiuEnable)
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
            ret = CameraIsp_RawStoreConfig(eNode, ptRawStoreCfg);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        else if (pCmdqIF && !bForceRiuEnable)
        {
            ret = CameraIsp_RawStoreConfig(eNode, ptRawStoreCfg);
        }
        else
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
            ret = CameraIsp_RawStoreConfig(eNode, ptRawStoreCfg);
            if (g_tIspMidHandler.nCmdQBufMode)
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        break;
    default:
        ISPMID_DBG("Camera raw store can't support this node.\n");
        ret = -1;
        break;
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return ret;
}

int CameraIspAlgo_LoadIQFile(u32 nCh, void **hnd)
{
    void *pIqBuf = NULL;
    int nIqSize;
    int nRetFileSize = 0, nAllocSize;
    int nChecksum = 0;

    if (!hnd)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 7346);
        return -1;
    }

    Cfg_InitDbgBuf(hnd);
    nIqSize = Cfg_GetDbgBufSize(*hnd);
    nAllocSize = ((nIqSize + 31) / 16) * 16;

    pIqBuf = CamOsMemCalloc(1, nAllocSize);
    if (pIqBuf)
    {
        nRetFileSize = CameraReadIqData(nCh, pIqBuf, nIqSize);

        if (nRetFileSize <= 0)
        {
            nRetFileSize = IspAlgoReadIqBinH(pIqBuf, nIqSize);
            ISPMID_DBG("Load default iq size = %d, GetDbgBufSize = %d\n", nRetFileSize, nIqSize);
        }

        nChecksum = cfg_InitBinInfo(*hnd, pIqBuf);

        if ((nRetFileSize > 0) && (*(int *)pIqBuf == nChecksum))
        {
            CamOsMemRelease(pIqBuf);
            return 0;
        }
    }

    ISPMID_ERR("%s, error!nRetFileSize = %d, checksum = 0x%x, *pIqBuf = 0x%x\n", __FUNCTION__, nRetFileSize, nChecksum, *(int *)pIqBuf);
    if (pIqBuf)
        CamOsMemRelease(pIqBuf);

    return -1;
}

void CameraIspAlgo_UnloadIQFile(u32 nSensorId, void **hnd)
{
    if (!hnd)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 7392);
        return;
    }

    cfg_ReleaseDBGInfo((ISP_DBGBUF_HANDLE **)hnd);
}

/* u32VirAddr is an address of the program */
int CameraCapture3AStatistic(u32 u32BufType, u32 u32VirAddr)
{
    int ret = 0;
    unsigned int nCopySize = 0;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[0];
    void *pAvgs;

    if (!pChData)
    {
        ISPMID_ERR("%s, data:NULL\n", __FUNCTION__);
        return -1;
    }

    if (u32BufType == 0)
    {
        pAvgs = pChData->tRefStatisticsBuf.pAE0;
        nCopySize = 0x1000;
        if (pAvgs && u32VirAddr && copy_to_user((void __user *)u32VirAddr, pAvgs, nCopySize))
            ret = -EFAULT;
    }
    else if (u32BufType == 1)
    {
        pAvgs = pChData->tRefStatisticsBuf.pAWB;
        nCopySize = 0x8700;
        if (pAvgs && u32VirAddr && copy_to_user((void __user *)u32VirAddr, pAvgs, nCopySize))
            ret = -EFAULT;
    }
    else
    {
        ISPMID_DBG("CameraCapture3AStatistic: Invalid type!!!!\n");
    }

    ISPMID_DBG("CameraCapture3AStatistic: type=%d , BufAddr=0x%X, nCopySize = %d\n", u32BufType, u32VirAddr, nCopySize);

    return ret;
}

int CameraGetAeStats(int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY)
{
    unsigned int nCopySize;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

    if ((nCh >= 4) || !pChData || !pAvgs || !pBlkX || !pBlkY)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    *pBlkX = pChData->tIspAttr.tAeWin.u2BlkNum_x;
    *pBlkY = pChData->tIspAttr.tAeWin.u2BlkNum_y;

    nCopySize = pChData->tIspAttr.tAeWin.u2BlkNum_x * pChData->tIspAttr.tAeWin.u2BlkNum_y * sizeof(MS_AE_AVGS);
    if (nCopySize >= nBufSize)
        nCopySize = nBufSize;

    if (!pChData->bChEnabled)
    {
        ISPMID_DBG("%s, NG\n", __FUNCTION__);
        return 0;
    }

    switch (nAeWinSel)
    {
    case 0:
        if (pChData->tRefStatisticsBuf.pAE0)
            memcpy(pAvgs, pChData->tRefStatisticsBuf.pAE0, nCopySize);
        else
            nCopySize = 0;
        break;
    case 1:
        if (pChData->tRefStatisticsBuf.pAE1)
            memcpy(pAvgs, pChData->tRefStatisticsBuf.pAE1, nCopySize);
        else
            nCopySize = 0;
        break;
    default:
        return 0;
    }

    return nCopySize;
}

int CameraGetAwbStats(int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY)
{
    unsigned int nCopySize = 0;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

    if ((nCh >= 4) || !pChData || !pAvgs || !pBlkX || !pBlkY)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    *pBlkX = pChData->tIspAttr.tAwbWin.u2BlkNum_x;
    *pBlkY = pChData->tIspAttr.tAwbWin.u2BlkNum_y;

    if (pChData->bChEnabled)
    {
        nCopySize = pChData->tIspAttr.tAwbWin.u2BlkNum_x * pChData->tIspAttr.tAwbWin.u2BlkNum_y * sizeof(MS_AWB_AVGS);
        if (nCopySize >= nBufSize)
            nCopySize = nBufSize;

        if (nAwbSrcSel == 1)
        {
            if (pChData->tRefStatisticsBuf.pAWB_short_frame)
                memcpy(pAvgs, pChData->tRefStatisticsBuf.pAWB_short_frame, nCopySize);
        }
        else
        {
            if (pChData->tRefStatisticsBuf.pAWB)
                memcpy(pAvgs, pChData->tRefStatisticsBuf.pAWB, nCopySize);
        }
    }

    return nCopySize;
}

int CameraGetHistoStats(int nCh, int nHistoSel, unsigned int nBufSize, u16 *pHisto)
{
    unsigned int nCopySize;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

    if ((nCh >= 4) || !pChData || !pHisto)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (!pChData->bChEnabled)
        return 0;

    nCopySize = (nBufSize >= 256) ? 256 : nBufSize;

    switch (nHistoSel)
    {
    case 0:
        if (!pChData->tRefStatisticsBuf.pHisto0)
            return 0;
        memcpy(pHisto, pChData->tRefStatisticsBuf.pHisto0, nCopySize);
        break;
    case 1:
        if (!pChData->tRefStatisticsBuf.pHisto1)
            return 0;
        memcpy(pHisto, (u8 *)pChData->tRefStatisticsBuf.pHisto0 + nCopySize, nCopySize);
        break;
    default:
        return 0;
    }

    return nCopySize;
}

int CameraGetAfStats(int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num)
{
    unsigned int nCopySize;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

    if ((nCh >= 4) || !pChData || !pAvgs)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (!pChData->bChEnabled || (row_num >= 16))
        return 0;

    if (!pChData->tRefStatisticsBuf.pAF)
        return 0;

    nCopySize = (nBufSize >= 432) ? 432 : nBufSize;
    memcpy(pAvgs, (void *)((u32)pChData->tRefStatisticsBuf.pAF + nCopySize * row_num), nCopySize);

    return nCopySize;
}

int CameraGetRgbIrHistoStats(int nCh, unsigned int nBufSize, u16 *pHisto)
{
    unsigned int nCopySize;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

    if ((nCh >= 4) || !pChData || !pHisto)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (!pChData->bChEnabled || (pChData->tIspAttr.eSnrRgbIrId == RGBIR_NONE))
        return 0;

    if (!pChData->tRefStatisticsBuf.pRGBIR)
        return 0;

    nCopySize = (nBufSize >= 512) ? 512 : nBufSize;
    memcpy(pHisto, pChData->tRefStatisticsBuf.pRGBIR, nCopySize);

    return nCopySize;
}

int CameraSetAF_ROI_Mode(int nCh, MS_CAM_AF_ROI_MODE *pROI_data)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 4) && pROI_data && pChData && hIsp)
    {
        pChData->tIspAttr.tAfWin.u16AfRoiMode = pROI_data->mode;
        pChData->tIspAttr.tAfWin.u16VerticalBlockNum = pROI_data->u32_vertical_block_number;

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfROIMode(hIsp, pChData->tIspAttr.tAfWin.u16AfRoiMode, pChData->tIspAttr.tAfWin.u16VerticalBlockNum);
        }
    }

    return ret_val;
}

int CameraGetAF_ROI_Mode(int nCh, MS_CAM_AF_ROI_MODE *pROI_data)
{
    IspMidChData_t *pIVar1;

    if (((nCh < 4) && (pROI_data != NULL)) && (pIVar1 = g_tIspMidHandler.pChData[nCh], pIVar1 != NULL))
    {
        pROI_data->mode = (u32)(pIVar1->tIspAttr).tAfWin.u16AfRoiMode;
        pROI_data->u32_vertical_block_number = (u32)(pIVar1->tIspAttr).tAfWin.u16VerticalBlockNum;
    }
    return 0;
}

int CameraSetAF_YParam(int nCh, MS_CAM_AF_YPARAM *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 4) && pdata && pChData && hIsp)
    {
        if (g_Cus3ABypassMode & 0x20)
            return ret_val;

        pChData->tIspAttr.tAfYParam.r = pdata->r;
        pChData->tIspAttr.tAfYParam.g = pdata->g;
        pChData->tIspAttr.tAfYParam.b = pdata->b;

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfYParam(hIsp, pChData->tIspAttr.tAfYParam.r, pChData->tIspAttr.tAfYParam.g, pChData->tIspAttr.tAfYParam.b);
        }
    }

    return ret_val;
}

int CameraGetAF_YParam(int nCh, MS_CAM_AF_YPARAM *pdata)
{
    u8 uVar1;
    IspMidChData_t *pIVar2;

    if (((nCh < 4) && (pdata != NULL)) && (pIVar2 = g_tIspMidHandler.pChData[nCh], pIVar2 != NULL))
    {
        uVar1 = (pIVar2->tIspAttr).tAfYParam.g;
        pdata->r = (pIVar2->tIspAttr).tAfYParam.r;
        pdata->g = uVar1;
        pdata->b = (pIVar2->tIspAttr).tAfYParam.b;
    }
    return 0;
}

int CameraSetAF_Source(int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 4) && pdata && pChData && hIsp)
    {
        pChData->tIspAttr.u8AfSource = *pdata;

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfSource(hIsp, (u8 *)pdata);
        }
    }

    return ret_val;
}

int CameraGetAF_Source(int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    if (((nCh < 4) && (pdata != NULL)) && (g_tIspMidHandler.pChData[nCh] != NULL))
    {
        *pdata = (u32)(g_tIspMidHandler.pChData[nCh]->tIspAttr).u8AfSource;
    }
    return 0;
}

int CameraSetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, u8 Win_id)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    u32 uVar2;
    int iVar3;
    u32 idx;
    MS_CAM_AF_WIN *pMVar4;
    u32 uVar6;
    IspAfSubWin_t *pIVar7;
    IspMidChData_t *pIVar8;
    ISP_AF_WIN af_win;

    idx = (u32)Win_id;
    pIVar8 = g_tIspMidHandler.pChData[nCh];
    af_win.x_start = nCh;
    af_win.y_start = (int)pAFWin;
    af_win.x_end = idx;
    handle = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pAFWin != NULL)) && (pIVar8 != NULL)) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        pMVar4 = pAFWin;
        pIVar7 = (pIVar8->tIspAttr).tAfWin.AfSubWin + idx;
        memcpy(&pIVar8->tIspAttr.tAfWin.AfSubWin[idx], pAFWin, sizeof(*pAFWin));
        uVar1 = IspMid_IsFrameMode(pIVar8->eRunningMode);
        if (uVar1 == 0)
        {
            uVar6 = (pIVar8->tIspAttr).tAfWin.u32InWidth;
            uVar2 = (pIVar8->tIspAttr).tAfWin.u32InHeight;
            af_win.x_start = uVar6 * pAFWin->start_x >> 10;
            af_win.y_start = uVar2 * pAFWin->start_y >> 10;
            af_win.x_end = pAFWin->end_x * uVar6 >> 10;
            af_win.y_end = uVar2 * pAFWin->end_y >> 10;
            iVar3 = DrvIsp_SetAfWin(handle,&af_win,idx);
            return iVar3;
        }
    }
    return 0;
}

int CameraGetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, u8 Win_id)
{
    IspAfSubWin_t *pIVar1;
    IspMidChData_t *pIVar3;

    if ((((nCh < 4) && (pAFWin != NULL)) && (pIVar3 = g_tIspMidHandler.pChData[nCh], pIVar3 != NULL)) && (((pIVar3->tSrInfo).nWidth != 0 && ((pIVar3->tSrInfo).nHeight != 0))))
    {
        pIVar1 = (pIVar3->tIspAttr).tAfWin.AfSubWin + Win_id;
        memcpy(pAFWin, &pIVar3->tIspAttr.tAfWin.AfSubWin[Win_id], sizeof(*pAFWin));
    }
    else
    {
        memset(pAFWin,0,0x10);
    }
    return 0;
}

int CameraSetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 4) && pAFFilterAttr && pChData && hIsp)
    {
        memcpy(&pChData->tIspAttr.tAfFilterAttr, pAFFilterAttr, sizeof(ISP_AF_FILTER_ATTR));

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfFilterAttr(hIsp, &pChData->tIspAttr.tAfFilterAttr);
        }
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 7828);
    }

    return ret_val;
}

int CameraGetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    u32 uVar1;

    if (((nCh < 4) && (pAFFilterAttr != NULL)) && (g_tIspMidHandler.pChData[nCh] != NULL))
    {
        memcpy(pAFFilterAttr,&(g_tIspMidHandler.pChData[nCh]->tIspAttr).tAfFilterAttr,0x54);
    }
    else
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("%s, line:%d error!\n","CameraGetAFFilterAttr",0x1eb4);
        }
    }
    return 0;
}

int CameraSetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq)
{
    u8 uVar3;
    ISP_DRV_HANDLE pvVar4;
    u32 uVar5;
    ISP_AF_FILTERSQ *pIVar6;
    int iVar7;
    MS_CAM_AF_SILTER_SQ *pMVar8;
    IspMidChData_t *pIVar10;

    pIVar10 = g_tIspMidHandler.pChData[nCh];
    pvVar4 = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pAFFilterSq != NULL)) && (pIVar10 != NULL)) && (pvVar4 != (ISP_DRV_HANDLE)0x0))
    {
        pIVar6 = &(pIVar10->tIspAttr).tAfFilterSq;
        pMVar8 = pAFFilterSq;
        memcpy(&pIVar10->tIspAttr.tAfFilterSq, pAFFilterSq, sizeof(*pAFFilterSq));
        uVar3 = IspMid_IsFrameMode(pIVar10->eRunningMode);
        if (uVar3 == 0)
        {
            iVar7 = DrvIsp_SetAfFilterSq(pvVar4,&(pIVar10->tIspAttr).tAfFilterSq);
            return iVar7;
        }
    }
    else
    {
        uVar5 = IspLogGetEn();
        if (uVar5 & 0x2)
        {
            CamOsPrintf("%s, line:%d error!\n","CameraSetAFFilterSq",0x1eca);
        }
    }
    return 0;
}

int CameraGetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq)
{
    u32 uVar3;
    ISP_AF_FILTERSQ *pIVar4;
    IspMidChData_t *pIVar6;

    if (((nCh < 4) && (pAFFilterSq != NULL)) && (pIVar6 = g_tIspMidHandler.pChData[nCh], pIVar6 != NULL))
    {
        pIVar4 = &(pIVar6->tIspAttr).tAfFilterSq;
        memcpy(pAFFilterSq, &pIVar6->tIspAttr.tAfFilterSq, sizeof(*pAFFilterSq));
    }
    else
    {
        uVar3 = IspLogGetEn();
        if (uVar3 & 0x2)
        {
            CamOsPrintf("%s, line:%d error!\n","CameraGetAFFilterSq",0x1ee9);
        }
    }
    return 0;
}

int CameraGetAeInitStatus(int nCh, CusAeInitParam_t *pStatus)
{
    IspMidChData_t *pChData;
    SensorShutterInfo_t ShutterInfo, ShutterHdrShortInfo;
    u32 GainMinInfo, GainMaxInfo;
    u32 GainHdrShortMinInfo, GainHdrShortMaxInfo;
    unsigned int nVifCh;
    u32 nSensorPlaneMode = 0;
    u32 nFps = 30000;

    pChData = g_tIspMidHandler.pChData[nCh];
    if ((nCh >= 4) || !pChData || !pStatus)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (!(pChData->nCtrlFlag & 0x10))
        return 0;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData);

    if (IspMid_IsHdrDivideMode(pChData) || DrvSensorGetPlaneMode(pChData->nSensorID, &nSensorPlaneMode))
        nSensorPlaneMode = 0;

    if (nSensorPlaneMode)
    {
        if (DrvSensorGetShutterInfo(nVifCh, &ShutterHdrShortInfo))
            return -1;
        if (DrvSensorGetAEMinMaxGain(nVifCh, &GainHdrShortMinInfo, &GainHdrShortMaxInfo))
            return -1;
        if (DrvSensorGetShutterInfo(DrvIsp_Vif_GetHdrChOffset() + nVifCh, &ShutterInfo))
            return -1;
        if (DrvSensorGetAEMinMaxGain(DrvIsp_Vif_GetHdrChOffset() + nVifCh, &GainMinInfo, &GainMaxInfo))
            return -1;
    }
    else
    {
        if (DrvSensorGetShutterInfo(nVifCh, &ShutterInfo))
            return -1;
        if (DrvSensorGetAEMinMaxGain(nVifCh, &GainMinInfo, &GainMaxInfo))
            return -1;

        memcpy(&ShutterHdrShortInfo, &ShutterInfo, sizeof(SensorShutterInfo_t));
        GainHdrShortMinInfo = GainMinInfo;
        GainHdrShortMaxInfo = GainMaxInfo;
    }

    if (DrvSensorGetFPS(pChData->nSensorID, &nFps))
    {
        CamOsPrintf("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
        CamOsPrintf("%s, line:%d DrvSensorGetFPS error (Channel, SensorPadID) = (%d, %d)!\n", __FUNCTION__, 7985, nVifCh, pChData->nSensorID);
        return -1;
    }

    memset(pStatus, 0, sizeof(CusAeInitParam_t));
    pStatus->Size = sizeof(CusAeInitParam_t);
    pStatus->shutter = pChData->tAe.tAeOutput.Shutter;
    pStatus->shutter_step = ShutterInfo.step;
    pStatus->shutter_min = ShutterInfo.min / 1000;
    pStatus->shutter_max = ShutterInfo.max / 1000;
    pStatus->sensor_gain = pChData->tAe.tAeOutput.SensorGain;
    pStatus->sensor_gain_min = GainMinInfo;
    pStatus->sensor_gain_max = GainMaxInfo;
    pStatus->shutterHDRShort_step = ShutterHdrShortInfo.step;
    pStatus->shutterHDRShort_min = ShutterHdrShortInfo.min / 1000;
    pStatus->shutterHDRShort_max = ShutterHdrShortInfo.max / 1000;
    pStatus->sensor_gainHDRShort_min = GainHdrShortMinInfo;
    pStatus->sensor_gainHDRShort_max = GainHdrShortMaxInfo;
    pStatus->isp_gain = 1024;
    pStatus->isp_gain_max = 0x3FFF;
    pStatus->FNx10 = 18;
    pStatus->fps = nFps;
    pStatus->AvgBlkX = pChData->tIspAttr.tAeWin.u2BlkNum_x;
    pStatus->AvgBlkY = pChData->tIspAttr.tAeWin.u2BlkNum_y;

    return 0;
}


int CameraGetAeCurStatus(int nCh, CusAEInfo_t *pStatus)
{
    u32 uVar1;
    int iVar2;
    IspMidChData_t *pIVar3;
    u32 local_1c[2];

    pIVar3 = g_tIspMidHandler.pChData[nCh];
    local_1c[0] = 0;
    if (((nCh < 4) && (pIVar3 != NULL)) && (pStatus != NULL))
    {
        iVar2 = 0;
        if (pIVar3->nCtrlFlag & 0x10)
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
            pStatus->AvgBlkX = (u32)(pIVar3->tIspAttr).tAeWin.u2BlkNum_x;
            pStatus->AvgBlkY = (u32)(pIVar3->tIspAttr).tAeWin.u2BlkNum_y;
            pStatus->Shutter = (pIVar3->tAe).tAeOutput.Shutter;
            pStatus->SensorGain = (pIVar3->tAe).tAeOutput.SensorGain;
            pStatus->IspGain = (pIVar3->tAe).tAeOutput.IspGain;
            pStatus->ShutterHDRShort = (pIVar3->tAe).tAeOutput.ShutterHDR;
            pStatus->SensorGainHDRShort = (pIVar3->tAe).tAeOutput.SensorGainHDR;
            pStatus->IspGainHDRShort = (pIVar3->tAe).tAeOutput.IspGainHDR;
            pStatus->PreAvgY = (pIVar3->tAe).tAeOutput.AvgYx10 / 10;
            pStatus->FNx10 = (u32)(pIVar3->tAe).tAeOutput.FNx10;
            if (DrvSensorGetFPS(pIVar3->nSensorID,local_1c))
            {
                CamOsPrintf("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
                CamOsPrintf("%s, line:%d DrvSensorGetFPS error (Channel, SensorPadID) = (%d, %d)!\n", __FUNCTION__, 8059, nCh, pIVar3->nSensorID);
                return -1;
            }
            pStatus->CurFPS = local_1c[0];
            CameraIspAlgo_GetAeHdrModeBySensorGainShutter ((pIVar3->tSrInfo).nAEGainCtrlNum,(pIVar3->tSrInfo).nAEShutterCtrlNum, (s8)pIVar3->eRunningMode,&pStatus->HDRCtlMode);
            iVar2 = 0;
            pStatus->PreWeightY = (pIVar3->tAe).tAeOutput.CurYx10;
        }
    }
    else
    {
        iVar2 = nCh;
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("%s, ch:%u data:NULL\n","CameraGetAeCurStatus",nCh);
        }
        iVar2 = -1;
    }
    return iVar2;
}

int CameraSetAeParam(int nCh, CusAEResult_t *pInput)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    AeOutput_t *pAe = &pChData->tAe.tAeOutput;
    unsigned int nVifCh = CameraIsp_GetVifChBySensorId(pChData);
    IspMidChData_t *pSync;
    u32 nCtrlFlag;
    u32 i;

    if ((nCh >= 4) || !pChData || !pInput)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if ((pChData->nCtrlFlag & 0x10) && (pChData->nFlagCus3A & 0x2))
    {
        pAe->Change = pInput->Change;
        if (pAe->Change)
        {
            pAe->Shutter = pInput->Shutter;
            pAe->SensorGain = pInput->SensorGain;
            pAe->IspGain = pInput->IspGain;
            pAe->ShutterHDR = pInput->ShutterHdrShort;
            pAe->SensorGainHDR = pInput->SensorGainHdrShort;
            pAe->IspGainHDR = pInput->IspGainHdrShort;
            pAe->i4BVx16384 = pInput->u4BVx16384;
            pAe->CurYx10 = pInput->AvgY * 10;
            pAe->AvgYx10 = pInput->AvgY * 10;
            pAe->CurY1x10 = pInput->AvgY * 10;
            pAe->AvgY1x10 = pInput->AvgY * 10;
            pAe->IsStable = MS_FALSE;
            pAe->IsReachBoundary = MS_FALSE;
            pAe->HistMaxY = 0;
            pChData->bForceIqUpdate = 1;
            pAe->FNx10 = pInput->FNx10;
            pAe->DebandFPS = pInput->DebandFPS;
            pAe->CurYx10 = pInput->WeightY;

            CameraIsp_SensorShutterGainCompensation(nVifCh, pChData);
        }

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            if (pAe->Change && (pChData->nCtrlFlag & 0x10))
            {
                CameraIsp_AddSensorShutterGainWorkQueue(nVifCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff);
                if (!pChData->bChEnabled)
                    return -1;
            }

            CameraIspAlgo_RefreshIqGainData(pChData);

            if ((pChData->nCtrlFlag & 0x1) && (pChData->IqNE0.dummy2 != 0xDB))
            {
                CameraIsp_AddDGainWorkQueue(nCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uIspGainFrmCntDiff);
                if (!pChData->bChEnabled)
                    return -1;
            }

            if (pChData->nCtrlFlag & 0x10)
            {
                IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 1);
                CameraIsp_SensorAeNotify(nVifCh, pChData, SENSOR_FRAME_ACTIVE);
            }
        }
        else
        {
            CameraIspAlgo_IQProcFrame(nCh, pChData, 1, 0);

            if (IspMid_IsSync3AMode(pChData))
            {
                for (i = 0; i < 4; i++)
                {
                    pSync = g_tIspMidHandler.pChData[i];
                    if (pSync && pSync->bChEnabled && (nCh != i) && (pSync->eChGroupID == pChData->eChGroupID))
                    {
                        memcpy(&pSync->tAe.tAeOutput, &pChData->tAe.tAeOutput, sizeof(AeOutput_t));
                        nCtrlFlag = g_tIspMidHandler.pChData[i]->nCtrlFlag;
                        g_tIspMidHandler.pChData[i]->nCtrlFlag = nCtrlFlag & ~0x30;
                        CameraIspAlgo_IQProcFrame(i, g_tIspMidHandler.pChData[i], 1, IspMid_IsSync3AMode(pChData));
                        g_tIspMidHandler.pChData[i]->nCtrlFlag = nCtrlFlag;
                    }
                }
            }
        }
    }

    return 0;
}

int CameraGetAwbCurStatus(int nCh, CusAWBInfo_t *pStatus)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    AwbOutput_t *pAwb;
    AeOutput_t *pAe;

    if ((nCh >= 4) || !pChData || !pStatus)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (pChData->nCtrlFlag & 0x20)
    {
        pAwb = &pChData->tAwb.tAwbOutput;
        pAe = &pChData->tAe.tAeOutput;

        pStatus->AvgBlkX = pChData->tIspAttr.tAwbWin.u2BlkNum_x;
        pStatus->AvgBlkY = pChData->tIspAttr.tAwbWin.u2BlkNum_y;
        pStatus->CurRGain = pAwb->tGain.nRgain;
        pStatus->CurGGain = pAwb->tGain.nGrgain;
        pStatus->CurBGain = pAwb->tGain.nBgain;
        pStatus->u4BVx16384 = pAe->i4BVx16384;
        pStatus->WeightY = pAe->CurYx10;

        if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
            pStatus->HDRMode = 1;
        else
            pStatus->HDRMode = 0;
    }

    return 0;
}

int CameraSetAwbParam(int nCh, CusAwbOutput_t *pParam)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    IspMidChData_t *pSync;
    AwbOutput_t *pAwb;
    int i;

    if ((nCh >= 4) || !pChData || !pParam)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if ((pChData->nCtrlFlag & 0x20) && (pChData->nFlagCus3A & 0x8))
    {
        if (pParam->Change)
        {
            pAwb = &pChData->tAwb.tAwbOutput;

            pAwb->tGain.nRgain = pParam->R_gain;
            pAwb->tGain.nGrgain = pParam->G_gain;
            pAwb->tGain.nGbgain = pParam->G_gain;
            pAwb->tGain.nBgain = pParam->B_gain;
            pAwb->nColorTmp = pParam->ColorTmp;
            pChData->bForceIqUpdate = 1;
        }

        if (IspMid_IsFrameMode(pChData->eRunningMode) && IspMid_IsSync3AMode(pChData))
        {
            for (i = 0; i < 4; i++)
            {
                pSync = g_tIspMidHandler.pChData[i];
                if (pSync && pSync->bChEnabled && (nCh != i) && (pSync->eChGroupID == pChData->eChGroupID))
                    memcpy(&pSync->tAwb.tAwbOutput, &pChData->tAwb.tAwbOutput, sizeof(AwbOutput_t));
            }
        }
    }

    return 0;
}

int CameraSetAeWinBlock(int nCh, u32 nBlkNumX, u32 nBlkNumY)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh >= 4) || !pChData || !hIsp)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if ((nBlkNumX != 32) || (nBlkNumY != 32))
    {
        ISPMID_ERR("[%s] error!AE block number must be 32x32. New is (%d, %d)\n", __FUNCTION__, nBlkNumX, nBlkNumY);
        return -1;
    }

    if (g_Cus3ABypassMode & 0x8)
        return ret_val;

    pChData->tIspAttr.tAeWin.u2BlkNum_x = nBlkNumX;
    pChData->tIspAttr.tAeWin.u2BlkNum_y = nBlkNumY;

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        ret_val = DrvIsp_SetAeWin(hIsp, &pChData->tIspAttr.tAeWin, &pChData->tIspAttr.tAeWinCrop, &pChData->tIspAttr.tAeWinCropMax);
    }

    return ret_val;
}

int CameraSetAeWinBlockRange(int nCh, RECT_t *pstRect)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;
    u16 u16OldBlkSizeX, u16OldBlkSizeY;
    RECT_t tOldAeWinCrop;

    if (!pChData || !pChData->bChEnabled || !hIsp)
        return -1;

    if (g_Cus3ABypassMode & 0x8)
        return ret_val;

    u16OldBlkSizeX = pChData->tIspAttr.tAeWin.u2BlkSize_x;
    u16OldBlkSizeY = pChData->tIspAttr.tAeWin.u2BlkSize_y;
    memcpy(&tOldAeWinCrop, &pChData->tIspAttr.tAeWinCrop, sizeof(RECT_t));

    pChData->tIspAttr.tAeWin.u2BlkSize_x = 0;
    pChData->tIspAttr.tAeWin.u2BlkSize_y = 0;
    pChData->tIspAttr.tAeWinCrop.x = pstRect->x * pChData->tIspAttr.u16InWidth >> 10;
    pChData->tIspAttr.tAeWinCrop.y = pstRect->y * pChData->tIspAttr.u16InHeight >> 10;
    pChData->tIspAttr.tAeWinCrop.w = pstRect->w * pChData->tIspAttr.u16InWidth >> 10;
    pChData->tIspAttr.tAeWinCrop.h = pstRect->h * pChData->tIspAttr.u16InHeight >> 10;

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        ret_val = DrvIsp_SetAeWin(hIsp, &pChData->tIspAttr.tAeWin, &pChData->tIspAttr.tAeWinCrop, &pChData->tIspAttr.tAeWinCropMax);
        if (ret_val == -1)
        {
            pChData->tIspAttr.tAeWin.u2BlkSize_x = u16OldBlkSizeX;
            pChData->tIspAttr.tAeWin.u2BlkSize_y = u16OldBlkSizeY;
            memcpy(&pChData->tIspAttr.tAeWinCrop, &tOldAeWinCrop, sizeof(RECT_t));
        }
    }

    return ret_val;
}

int CameraSetAwbWinBlock(int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 4) && pChData && hIsp && !(g_Cus3ABypassMode & 0x10))
    {
        pChData->tIspAttr.tAwbWin.u2BlkNum_x = (nBlkNumX >= 128) ? 128 : ((nBlkNumX < 6) ? 6 : nBlkNumX);
        pChData->tIspAttr.tAwbWin.u2BlkNum_y = (nBlkNumY >= 90) ? 90 : ((nBlkNumY < 5) ? 5 : nBlkNumY);
        pChData->tIspAttr.tAwbWin.AccEnhanceRatio = acc_enh_ratio;

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAwbWin(hIsp, (ISP_AWB_WIN *)&pChData->tIspAttr.tAwbWin, &pChData->tIspAttr.tAwbWinCrop, &pChData->tIspAttr.tAwbWinCropMax);
        }
    }

    return ret_val;
}

int CameraSetAwbWinBlockRange(int nCh, RECT_t *pstRect)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;
    RECT_t tOldAwbWinCrop;

    if (!pChData || !pChData->bChEnabled || !hIsp)
        return -1;

    if (g_Cus3ABypassMode & 0x10)
        return ret_val;

    memcpy(&tOldAwbWinCrop, &pChData->tIspAttr.tAwbWinCrop, sizeof(RECT_t));

    pChData->tIspAttr.tAwbWinCrop.x = pstRect->x * pChData->tIspAttr.u16InWidth >> 10;
    pChData->tIspAttr.tAwbWinCrop.y = pstRect->y * pChData->tIspAttr.u16InHeight >> 10;
    pChData->tIspAttr.tAwbWinCrop.w = pstRect->w * pChData->tIspAttr.u16InWidth >> 10;
    pChData->tIspAttr.tAwbWinCrop.h = pstRect->h * pChData->tIspAttr.u16InHeight >> 10;

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        ret_val = DrvIsp_SetAwbWin(hIsp, (ISP_AWB_WIN *)&pChData->tIspAttr.tAwbWin, &pChData->tIspAttr.tAwbWinCrop, &pChData->tIspAttr.tAwbWinCropMax);
        if (ret_val == -1)
        {
            memcpy(&pChData->tIspAttr.tAwbWinCrop, &tOldAwbWinCrop, sizeof(RECT_t));
        }
    }

    return ret_val;
}

int CameraGetAwbWinBlock(int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio)
{
    ISP_DRV_HANDLE pvVar1;
    IspMidChData_t *pIVar2;

    pIVar2 = g_tIspMidHandler.pChData[nCh];
    pvVar1 = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pIVar2 != NULL)) && (pvVar1 != (ISP_DRV_HANDLE)0x0)) && (((pnBlkNumX != NULL && (pnBlkNumY != NULL)) && (pacc_enh_ratio != NULL))))
    {
        *pnBlkNumX = (u32)(pIVar2->tIspAttr).tAwbWin.u2BlkNum_x;
        *pnBlkNumY = (u32)(pIVar2->tIspAttr).tAwbWin.u2BlkNum_y;
        *pacc_enh_ratio = (pIVar2->tIspAttr).tAwbWin.AccEnhanceRatio;
    }
    return 0;
}

int CameraSetHistoWins(int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    int iVar2;
    IspMidChData_t *pIVar3;
    ISP_HISTO_WIN isp_histo_win;

    pIVar3 = g_tIspMidHandler.pChData[nCh];
    *(u32 *)&isp_histo_win = nCh;
    *(u32 *)((char *)&isp_histo_win + 4) = pHistoWin;
    handle = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pHistoWin != NULL)) && (pIVar3 != NULL)) && ((handle != (ISP_DRV_HANDLE)0x0 && ((g_Cus3ABypassMode & 0x8) == 0))))
    {
        isp_histo_win.u2Stawin_x_offset = pHistoWin->u2Stawin_x_offset;
        isp_histo_win.u2Stawin_x_size = pHistoWin->u2Stawin_x_size;
        isp_histo_win.u2Stawin_y_offset = pHistoWin->u2Stawin_y_offset;
        isp_histo_win.u2Stawin_y_size = pHistoWin->u2Stawin_y_size;
        uVar1 = IspMid_IsFrameMode(pIVar3->eRunningMode);
        if (uVar1 == 0)
        {
            iVar2 = DrvIsp_SetHistoWins(handle,&isp_histo_win,(u32)pHistoWin->u2WinIdx);
            return iVar2;
        }
    }
    return 0;
}

int CameraGetHistoWins(int nCh, MS_CAM_AE_HIST_WIN *pHistoWin)
{
    ISP_DRV_HANDLE handle;
    int iVar1;
    IspMidChData_t *pIVar2;
    ISP_HISTO_WIN isp_histo_win;

    pIVar2 = g_tIspMidHandler.pChData[nCh];
    *(u32 *)&isp_histo_win = nCh;
    *(u32 *)((char *)&isp_histo_win + 4) = pHistoWin;
    handle = DrvIsp_GetHandle();
    if (((nCh < 4) && (pHistoWin != NULL)) && (pIVar2 != NULL))
    {
        iVar1 = 0;
        if (handle != (ISP_DRV_HANDLE)0x0)
        {
            iVar1 = DrvIsp_GetHistoWins(handle,&isp_histo_win,(u32)pHistoWin->u2WinIdx);
            if (iVar1 == 0)
            {
                pHistoWin->u2Stawin_x_offset = isp_histo_win.u2Stawin_x_offset;
                pHistoWin->u2Stawin_x_size = isp_histo_win.u2Stawin_x_size;
                pHistoWin->u2Stawin_y_offset = isp_histo_win.u2Stawin_y_offset;
            }
            else
            {
                isp_histo_win.u2Stawin_y_size = 0;
                pHistoWin->u2Stawin_x_offset = 0;
                pHistoWin->u2Stawin_x_size = 0;
                pHistoWin->u2Stawin_y_offset = 0;
            }
            pHistoWin->u2Stawin_y_size = isp_histo_win.u2Stawin_y_size;
        }
    }
    else
    {
        iVar1 = 0;
    }
    return iVar1;
}

int CameraGetAfCurStatus(int nCh, CusAFInfo_t *pStatus)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    unsigned int nVifCh = CameraIsp_GetVifChBySensorId(pChData);
    u32 nCurPos = 0, nMaxPos = 0, nMinPos = 0;

    if ((nCh >= 4) || !pChData || !pStatus)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (DrvVcmGetCurPos(nVifCh, &nCurPos) < 0)
        return -1;

    if (DrvVcmGetMinMaxPos(nVifCh, &nMinPos, &nMaxPos) < 0)
        return -1;

    pStatus->CurPos = nCurPos;
    pStatus->MinPos = nMinPos;
    pStatus->MaxPos = nMaxPos;

    return 0;
}

int CameraSetAfParam(int nCh, CusAfResult_t *pInput)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    unsigned int nVifCh = CameraIsp_GetVifChBySensorId(pChData);

    if ((nCh >= 4) || !pChData || !pInput)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (pInput->Change)
    {
        DrvVcmSetPos(nVifCh, pInput->NextPos);
    }

    return 0;
}

int CameraIsp_EnableChannel3A(unsigned int nSerialCh, u32 nFlagCus3A)
{
    u32 uVar1;
    int iVar2;
    IspMidChData_t *pChData;

    pChData = g_tIspMidHandler.pChData[nSerialCh];
    if (nSerialCh < 4)
    {
        if (pChData == NULL)
        {
            uVar1 = IspLogGetEn();
            if ((uVar1 & 8) == 0)
            {
                return 0;
            }
            CamOsPrintf("Cus3A Ch:[%u], data:%p\n",nSerialCh,0);
        }
        else
        {
            if ((((nFlagCus3A & 0x2) != 0) && ((g_Cus3ABypassMode & 0x1) == 0)) && ((pChData->nCtrlFlag & 0x10) != 0))
            {
                uVar1 = pChData->nFlagCus3A | 2;
            }
            else
            {
                uVar1 = pChData->nFlagCus3A & 0xfffffffd;
            }
            if ((((nFlagCus3A & 0x8) != 0) && ((g_Cus3ABypassMode & 0x2) == 0)) && ((pChData->nCtrlFlag & 0x20) != 0))
            {
                uVar1 = uVar1 | 8;
            }
            else
            {
                uVar1 = uVar1 & 0xfffffff7;
            }
            if ((((nFlagCus3A & 0x10) != 0) && ((g_Cus3ABypassMode & 0x4) == 0)) && ((pChData->nCtrlFlag & 0x40) != 0))
            {
                uVar1 = uVar1 | 0x10;
            }
            else
            {
                uVar1 = uVar1 & 0xffffffef;
            }
            pChData->nFlagCus3A = uVar1;
            CameraIsp_3A_FrameCntInit(pChData,nSerialCh);
        }
        iVar2 = 0;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("%s, ch:%u out-of-range!\n","CameraIsp_EnableChannel3A",nSerialCh);
        }
        iVar2 = -1;
    }
    return iVar2;
}

int CameraIsp_EnableCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn)
{
    u32 uVar1;
    u32 nFlagCus3A;

    if (3 < nSerialCh)
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("%s, ch:%u out-of-range!\n","CameraIsp_EnableCus3A",nSerialCh);
        }
        return -1;
    }
    if (((pEn == NULL) || (pEn->bAE == 0)) || ((g_Cus3ABypassMode & 0x1) != 0))
    {
        g_tIspMidHandler.nFlagCus3A[nSerialCh] = g_tIspMidHandler.nFlagCus3A[nSerialCh] & 0xfffffffd;
        if (pEn != NULL) goto LAB_0003fa8a;
LAB_0003fad4:
        g_tIspMidHandler.nFlagCus3A[nSerialCh] = g_tIspMidHandler.nFlagCus3A[nSerialCh] & 0xfffffff7;
        if (pEn != NULL) goto LAB_0003faa2;
    }
    else
    {
        g_tIspMidHandler.nFlagCus3A[nSerialCh] = g_tIspMidHandler.nFlagCus3A[nSerialCh] | 2;
LAB_0003fa8a:
        if ((pEn->bAWB == 0) || ((g_Cus3ABypassMode & 0x2) != 0)) goto LAB_0003fad4;
        g_tIspMidHandler.nFlagCus3A[nSerialCh] = g_tIspMidHandler.nFlagCus3A[nSerialCh] | 8;
LAB_0003faa2:
        if ((pEn->bAF != 0) && ((g_Cus3ABypassMode & 0x4) == 0))
        {
            nFlagCus3A = g_tIspMidHandler.nFlagCus3A[nSerialCh] | 0x10;
            goto LAB_0003fab6;
        }
    }
    nFlagCus3A = g_tIspMidHandler.nFlagCus3A[nSerialCh] & 0xffffffef;
LAB_0003fab6:
    g_tIspMidHandler.nFlagCus3A[nSerialCh] = nFlagCus3A;
    CameraIsp_EnableChannel3A(nSerialCh,nFlagCus3A);
    if ((pEn != NULL) && (uVar1 = IspLogGetEn(), (uVar1 & 0x1) != 0))
    {
        CamOsPrintf("[%d] AE=%d, AWB=%d, AF=%d, nFlagCus3A = 0x%02X\n",nSerialCh,pEn->bAE,pEn->bAWB, pEn->bAF,g_tIspMidHandler.nFlagCus3A[nSerialCh]);
    }
    return 0;
}

int CameraIsp_GetStatusCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nSerialCh];

    if ((nSerialCh >= 4) || !pChData)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nSerialCh);
        return -1;
    }

    if (pEn && (pChData->nFlagCus3A & 0x2))
        pEn->bAE = 1;
    else
        pEn->bAE = 0;

    if (pEn && (pChData->nFlagCus3A & 0x8))
        pEn->bAWB = 1;
    else
        pEn->bAWB = 0;

    if (pEn && (pChData->nFlagCus3A & 0x10))
        pEn->bAF = 1;
    else
        pEn->bAF = 0;

    return 0;
}

int CameraIsp_SensorI2cRead(unsigned int nCh, CusSensorI2cParam *ptI2cParam)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    SensorI2cParam tParam;

    if ((nCh >= 4) || !pChData || (pChData->nSensorID >= 5))
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    memcpy(&tParam, ptI2cParam, sizeof(SensorI2cParam));
    DrvSensorI2cRead(pChData->nSensorID, &tParam);
    ptI2cParam->u32Data = tParam.u32Data;

    return 0;
}

int CameraIsp_SensorI2cWrite(unsigned int nCh, CusSensorI2cParam *ptI2cParam)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    SensorI2cParam tParam;

    if ((nCh >= 4) || !pChData || (pChData->nSensorID >= 5))
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    memcpy(&tParam, ptI2cParam, sizeof(SensorI2cParam));
    DrvSensorI2cWrite(pChData->nSensorID, &tParam);

    return 0;
}

int CameraIsp_GetFrameMetaDataInfo(u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo)
{
    u32 uVar1;
    IspFramePtsData_t *pIVar2;
    int iVar3;
    MS_U32 MVar4;
    MS_U32 MVar5;

    if ((nSerialCh < 4) && (ptFrameMetaInfo != NULL))
    {
        iVar3 = 0;
        pIVar2 = tIspFramePtsData;
        do
        {
            if (*(int *)((int)&ptFrameMetaInfo->u64Pts + 4) == *(int *)((int)&pIVar2->u64FramePTS + 4) && (int)ptFrameMetaInfo->u64Pts == (int)pIVar2->u64FramePTS)
            {
                MVar4 = tIspFramePtsData[iVar3].u32FenceID;
                ptFrameMetaInfo->u32Shutter = tIspFrameMetaDataPool[MVar4].u32Shutter;
                MVar5 = tIspFrameMetaDataPool[MVar4].u32ColorTmp;
                ptFrameMetaInfo->u32SensorGain = tIspFrameMetaDataPool[MVar4].u32SensorGain;
                ptFrameMetaInfo->u32ColorTmp = MVar5;
                return 0;
            }
            iVar3 = iVar3 + 1;
            pIVar2 = pIVar2 + 1;
        } while (iVar3 != 0x10);
    }
    else
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("%s, ch:%u data:NULL\n","CameraIsp_GetFrameMetaDataInfo",nSerialCh);
        }
    }
    return -1;
}

int CameraIsp_SaveFrameMetaDataInfoToPool(IspMidChData_t *pChData)
{
    u16 nFenceID;
    u8 u8CurDbgInfoIndex;

    if (!pChData)
    {
        ISPMID_ERR("%s, data:NULL\n", __FUNCTION__);
        return -1;
    }

    nFenceID = pChData->nFrameCount % 16;
    u8CurDbgInfoIndex = pChData->tDbgInfo.nLastFrameIndex;

    tIspFrameMetaDataPool[nFenceID].u32Shutter = pChData->tDbgInfo.Shutter[(u8CurDbgInfoIndex + 3) % 6];
    tIspFrameMetaDataPool[nFenceID].u32SensorGain = pChData->tDbgInfo.SensorGain[(u8CurDbgInfoIndex + 3) % 6];
    tIspFrameMetaDataPool[nFenceID].u32ColorTmp = pChData->tDbgInfo.ColorTmp[u8CurDbgInfoIndex];

    return 0;
}

int CameraIsp_SetNextFramePTS(CameraSetFramePts_t *ptSetFramePts)
{
    IspMidChData_t *pChData;
    u16 nFenceID;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pChData = g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh];
    if (!ptSetFramePts || !pChData)
    {
        ISPMID_ERR("[%s] pChData: %p, ptSetFramePts: %p\n", __FUNCTION__, pChData, ptSetFramePts);
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return -1;
    }

    nFenceID = pChData->nFrameCount & 0xf;

    if (tIspFramePtsData[nIspFramePtsDataIndex].u64FramePTS == ptSetFramePts->u64NextPTS)
    {
        tIspFramePtsData[nIspFramePtsDataIndex].u32FenceID = nFenceID;
    }
    else
    {
        tIspFramePtsData[nIspFramePtsDataIndex].u32FenceID = nFenceID;
        tIspFramePtsData[nIspFramePtsDataIndex].u64FramePTS = ptSetFramePts->u64NextPTS;
        nIspFramePtsDataIndex++;
        if (nIspFramePtsDataIndex >= 16)
            nIspFramePtsDataIndex = 0;
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return 0;
}

int CameraIspEnableIrq(CameraIrqMode_e eMode, u32 u32Enable)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    return DrvIsp_EnableIrq(hIsp, (IspIrqMode_e)eMode, u32Enable);
}

int CameraIspCheckIrq(CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    return DrvIsp_CheckIrq(hIsp, (IspIrqMode_e)eMode, (IspIrqStatus_e *)eStatus);
}

int CameraIsp_GetIrqNum(u32 *pIrqNum)
{
    *pIrqNum = DrvIsp_GetIrqNum();

    return 0;
}

int CameraIsp_Suspend(void)
{
    return DrvIsp_Suspend();
}

int CameraIsp_Resume(void)
{
    return DrvIsp_Resume();
}

int CameraCheckExtWdma420(void)
{
    return DrvIsp_IsExtWdma420();
}

int CameraIspAssignMetadataBuffer(u32 nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer)
{
    u8 Win_id;
    u32 uVar1;
    void *__src;
    int iVar2;
    IspMidChData_t *pIVar3;
    MS_CAM_AF_WIN *pAFWin;
    MS_CAM_AF_ROI_MODE stAfRoiMode;

    stAfRoiMode.mode = nSerialCh;
    stAfRoiMode.u32_vertical_block_number = (MS_U32)pstMetaBuffer;
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    if (nSerialCh < 4)
    {
        pIVar3 = g_tIspMidHandler.pChData[nSerialCh];
        if ((pIVar3 != NULL) && (pstMetaBuffer != NULL))
        {
            iVar2 = 0;
            pstMetaBuffer->MetadataType = 0;
            CameraGetAF_ROI_Mode(nSerialCh,&stAfRoiMode);
            pstMetaBuffer->eWinLayout = stAfRoiMode.mode;
            pstMetaBuffer->u16WinBlockNumX = 0x10;
            pstMetaBuffer->u16WinBlockNumY = (u16)stAfRoiMode.u32_vertical_block_number;
            pAFWin = (MS_CAM_AF_WIN *)pstMetaBuffer->stWinPos;
            do
            {
                Win_id = (u8)iVar2;
                iVar2 = iVar2 + 1;
                CameraGetAFWindow(nSerialCh,pAFWin,Win_id);
                pAFWin = pAFWin + 1;
            } while (iVar2 != 0x10);
            __src = (pIVar3->tRefStatisticsBuf).pAF;
            if (__src == NULL)
            {
                iVar2 = 0;
            }
            else
            {
                iVar2 = 0;
                memcpy(pstMetaBuffer + 1,__src,0x1b00);
            }
            goto LAB_0003fdfa;
        }
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("[%s] pChData: %p, pstMetaBuffer: %p\n","CameraIspAssignMetadataBuffer",pIVar3, pstMetaBuffer);
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("%s, ch:%u out-of-range!\n","CameraIspAssignMetadataBuffer",nSerialCh);
        }
    }
    iVar2 = -1;
LAB_0003fdfa:
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    return iVar2;
}

void CameraIsp_TriggerFrameEvent(u32 nSerialCh, u32 nType)
{
    IspmidFrameEvent(nSerialCh, nType);
}

void CameraIsp_TriggerAlgoEvent(u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    IspmidAlgoEvent(nSerialCh, eType, bEn);
}

int CameraISP_ImageGetResolution(u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth)
{
    IspMidChData_t *pChData;

    *pu32width = 0;
    *pu32height = 0;

    if (u32channel >= 4)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9047);
        return -1;
    }

    pChData = g_tIspMidHandler.pChData[u32channel];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9054);
        return -1;
    }

    switch (u32Node)
    {
    case 2:
        *pu32width = pChData->tIspAttr.tCrop.w;
        *pu32height = pChData->tIspAttr.tCrop.h;
        *pu32PixelDepth = 2;
        break;
    case 1:
        *pu32width = pChData->tIspAttr.tCrop.w;
        *pu32height = pChData->tIspAttr.tCrop.h;
        *pu32PixelDepth = pChData->tIspAttr.eIspDataPrecision;
        break;
    default:
        *pu32width = pChData->tIspAttr.u16IQWidth;
        *pu32height = pChData->tIspAttr.u16IQHeight;
        *pu32PixelDepth = ISP_DATAPRECISION_16;
        break;
    }

    return 0;
}

int CameraISP_ImageStoreGetCounter(u32 u32Channel, u32 *pu32IspImageStoreCounter)
{
    IspMidChData_t *pChData;

    if (u32Channel >= 4)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9087);
        return -1;
    }

    pChData = g_tIspMidHandler.pChData[u32Channel];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9095);
        return -1;
    }

    *pu32IspImageStoreCounter = pChData->nIspImageStoreCounter & 0x7FFFFFFF;
    ISPMID_INFO("[%s] nIspImageStoreCounter = 0x%x\n", __FUNCTION__, pChData->nIspImageStoreCounter);

    return 0;
}

void CameraISP_ImageStoreDoneProc(void *pData, void *pParam)
{
    IspMidChData_t *pChData = (IspMidChData_t *)pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9114);
        return;
    }

    if (pChData->nIspImageStoreCounter == 1)
    {
        ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

        DrvIsp_ExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 1);
        ISPMID_DBG("\n[YUV ImageStoreDone]\n");
    }

    pChData->nIspImageStoreCounter++;
}

MS_BOOL CameraIspCheckExtDmaRequestFromTool(u32 nCh, u32 *pAddr)
{
    MS_BOOL bRet = 0;
    IspMidChData_t *pChData;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pChData = g_tIspMidHandler.pChData[nCh];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9141);
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return bRet;
    }

    if (pChData->bReqExtDmaFrmToolEn)
    {
        *pAddr = pChData->u32ExtDmaCapBufMiuAddr;
        pChData->bReqExtDmaFrmToolEn = 0;
        ISPMID_DBG("[%s] Ch = %d\n", __FUNCTION__, nCh);
        bRet = 1;
        pChData->nIspImageStoreCounter++;
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return bRet;
}

int CameraISP_ImageStoreEnable(u32 u32Channel, u32 u32Enable, u32 u32PhysicalAddr, u32 u32Width, u32 u32Height, u32 u32Node)
{
    u8 uVar1;
    MS_BOOL MVar2;
    ISP_DRV_HANDLE handle;
    u32 uVar3;
    int iVar4;
    char *pcVar5;
    MS_U32 MVar6;
    WDMA_PATH eExtWdmaPath;
    IspMidChData_t *pData;
    u16 local_78;
    CameraRawStoreCfg_t tRawStoreCfg;

    pData = g_tIspMidHandler.pChData[u32Channel];
    handle = DrvIsp_GetHandle();
    if (((3 < u32Channel) || (pData == NULL)) || (pData->bChEnabled == 0))
    {
        uVar3 = IspLogGetEn();
        if (!(uVar3 & 0x2))
        {
            return -1;
        }
        CamOsPrintf("%s, line:%d error!\n","CameraISP_ImageStoreEnable",0x23d6);
        return -1;
    }
    if (u32Enable != 0)
    {
        if (u32Node < 4)
        {
            if ((((pData->tIspAttr).tCrop.w + 3 & 0xfffffffc) != u32Width) || ((pData->tIspAttr).tCrop.h != u32Height))
            {
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x2)
                {
                    CamOsPrintf("%s, line:%d error!\n","CameraISP_ImageStoreEnable",0x23ed);
                }
                uVar3 = IspLogGetEn();
                if (!(uVar3 & 0x2))
                {
                    return -1;
                }
                MVar6 = (pData->tIspAttr).tCrop.h;
                uVar3 = (pData->tIspAttr).tCrop.w;
LAB_000409ac:
                CamOsPrintf("Input w,h=%d,%d, Ch w,h=%d,%d\n",u32Width,u32Height,uVar3,MVar6);
                return -1;
            }
            if (u32Node == 2)
            {
                uVar3 = IspLogGetEn();
                if (!(uVar3 & 0x2))
                {
                    return -1;
                }
                pcVar5 = "[%s] I6e don\'t support P0TAIL raw capture via DMA6! Please use P0HEAD node to capture\n";
LAB_000409c8:
                CamOsPrintf(pcVar5,"CameraISP_ImageStoreEnable");
                return -1;
            }
        }
        else if (u32Node - 4 < 4)
        {
            if ((u32Width != ((int)((pData->tIspAttr).u16IQWidth + 3) >> 2) * 4) || ((pData->tIspAttr).u16IQHeight != u32Height))
            {
                uVar3 = IspLogGetEn();
                if (uVar3 & 0x2)
                {
                    CamOsPrintf("%s, line:%d error!\n","CameraISP_ImageStoreEnable",0x2400);
                }
                uVar3 = IspLogGetEn();
                if (!(uVar3 & 0x2))
                {
                    return -1;
                }
                uVar3 = (u32)(pData->tIspAttr).u16IQWidth;
                MVar6 = (MS_U32)(pData->tIspAttr).u16IQHeight;
                goto LAB_000409ac;
            }
            iVar4 = DrvIsp_IsExtWdma420();
            if (((iVar4 != 0) && (u32Node == 4)) && (MVar2 = DrvIsp_IsExtWdmaActEnable(handle), MVar2 != 0))
            {
                uVar3 = IspLogGetEn();
                if (!(uVar3 & 0x2))
                {
                    return -1;
                }
                pcVar5 = "[%s] DMA420 is NOT available!!!\n";
                goto LAB_000409c8;
            }
        }
        iVar4 = DrvIsp_IsExtWdma420();
        if ((iVar4 != 0) && (u32Node == 4))
        {
            DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT,CameraISP_ImageStoreLineCntHitProc, pData);
        }
        iVar4 = DrvIsp_IsExtWdma420();
        if (((iVar4 == 0) || (u32Node != 4)) || (uVar1 = IspMid_IsFrameMode(pData->eRunningMode), uVar1 != 1))
        {
            memset(&tRawStoreCfg.eBayerID, 0, sizeof(tRawStoreCfg) - offsetof(CameraRawStoreCfg_t, eBayerID));
            local_78 = (u16)u32Enable;
            tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
            tRawStoreCfg.nPitch[0] = u32Width << 1;
            tRawStoreCfg.nHeight = u32Height;
            u32PhysicalAddr = u32PhysicalAddr + 0xf & 0x7ffffff0;
            tRawStoreCfg.nIsRawStoreAutoMode = 1;
            tRawStoreCfg.u16DmaEn = local_78;
            tRawStoreCfg.u16CropEn = local_78;
            tRawStoreCfg.tExtWdmaCrop.height = u32Height;
            tRawStoreCfg.nPitch[1] = tRawStoreCfg.nPitch[0];
            tRawStoreCfg.nWidth = u32Width;
            tRawStoreCfg.nPhysAddr[0] = u32PhysicalAddr;
            tRawStoreCfg.nPhysAddr[1] = u32PhysicalAddr;
            tRawStoreCfg.tExtWdmaCrop.width = u32Width;
            CameraRawStore(u32Channel,u32Node,&tRawStoreCfg);
        }
        else
        {
            pData->bReqExtDmaFrmToolEn = 1;
            pData->u32ExtDmaCapBufMiuAddr = u32PhysicalAddr;
        }
        uVar3 = IspLogGetEn();
        if (uVar3 & 0x1)
        {
            CamOsPrintf("Node = %d, width:%d, height:%d, u32PhysicalAddr:0x%x\n",u32Node,u32Width, u32Height,u32PhysicalAddr);
        }
        goto LAB_00040964;
    }
    iVar4 = DrvIsp_IsExtWdma2();
    if (((iVar4 == 0) && (iVar4 = DrvIsp_IsExtWdma420(), iVar4 == 0)) || (u32Node != 2))
    {
        switch(u32Node)
        {
            case 0:
            goto code_r0x00040a8c;
            case 2:
            case 4:
            case 6:
            case 7:
            if (u32Node == 4)
            {
                eExtWdmaPath = ISP_WDMA_ISP_OUT;
            }
            else
            {
                eExtWdmaPath = ISP_WDMA_RGBIR_IN;
            }
            DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT,(DrvIspCallback)0x0,NULL);
            uVar1 = IspMid_IsFrameMode(pData->eRunningMode);
            if (uVar1 == 0)
            {
                DrvIsp_ExtWdmaActDisable(handle,eExtWdmaPath,1);
            }
            uVar3 = IspLogGetEn();
            if (uVar3 & 0x1)
            {
                CamOsPrintf("Disable ISP ExtWDMA\n");
            }
        }
    }
    else
    {
        code_r0x00040a8c: CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
        DrvIsp_RawStorePipeDisable(handle,0);
        DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_WDMA0_DONE,(DrvIspCallback)0x0,NULL) ;
        if (g_tIspMidHandler.nCmdQBufMode != 0)
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    }
LAB_00040964:
    pData->nIspImageStoreCounter = 0;
    return 0;
}

void CameraIsp_HdrPipeRdmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (IspMidChData_t *)pData;
    CameraRawStoreCfg_t tRawStoreCfg;
    CameraRawFetchCfg_t tRawFetchCfg;

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9336);
        return;
    }

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    memset(&tRawStoreCfg, 0, sizeof(CameraRawStoreCfg_t));
    memset(&tRawFetchCfg, 0, sizeof(CameraRawFetchCfg_t));

    tRawStoreCfg.nIsRawStoreAutoMode = 1;
    tRawStoreCfg.nIsRawStoreRingMode = 1;
    tRawFetchCfg.nIsRawFetchAutoMode = 1;
    tRawFetchCfg.nIsRawFetchRingMode = 1;
    tRawFetchCfg.eHdrType = (CameraHDRType_e)pChData->tIspAttr.eHdrType;

    if (pChData->nIspImageStoreCounter == 0)
    {
        tRawStoreCfg.nPhysAddr[0] = (pChData->nCapHdrPipeBufMiuAddr + 0xF) & 0x7FFFFFF0;
        tRawFetchCfg.nPhysAddr = (pChData->nCapHdrPipeBufMiuAddr + 0xF) & 0x7FFFFFF0;
    }
    else
    {
        tRawStoreCfg.nPhysAddr[0] = (g_tIspMidHandler.tP1Buf.nMiuAddr + 0xF) & 0x7FFFFFF0;
        tRawStoreCfg.nHeight = g_tIspMidHandler.tP1Buf.nHeight;
        tRawFetchCfg.nPhysAddr = (g_tIspMidHandler.tP1Buf.nMiuAddr + 0xF) & 0x7FFFFFF0;
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_RDMA1_DONE, NULL, NULL);
    }

    CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
    CameraIsp_RawStoreConfig(eRawStoreNode_P1HEAD, &tRawStoreCfg);
    CameraIsp_RawFetchConfig(eRawFetchNode_P1HEAD, &tRawFetchCfg);
    if (g_tIspMidHandler.nCmdQBufMode)
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);

    pChData->nIspImageStoreCounter++;

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

void CameraIsp_CaptureHdrRawRdmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (IspMidChData_t *)pData;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIFOld;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 0x24b0);
        return;
    }

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pCmdqIFOld = g_tIspMidHandler.pCurMhalCmdQ;
    pCmdqIF = g_tIspMidHandler.pLocalMhalCmdQ;

    if (pChData->nIspImageStoreCounter & 0x80000000)
    {
        if (((pChData->nIspImageStoreCounter & 0x7FFFFFFF) == 0) && pChData->nCapHdrPipeBufMiuAddr)
        {
            if (pCmdqIF)
            {
                g_tIspMidHandler.pCurMhalCmdQ = pCmdqIF;
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
                DrvIsp_ClrCmdqIrq(hIsp, 0x100);
                CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_RDMA1_DONE);
                DrvIsp_ClrCmdqIrq(hIsp, 0x100);
                DrvIsp_RawFetchPitchAddrConfig(hIsp, 1, g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, pChData->nCapHdrPipeBufMiuAddr, 0, 0, g_tIspMidHandler.tP1Buf.nPitch, 0);
                DrvIsp_SetDebugFenceID(hIsp, 5, 0xAA);
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;
            pChData->nIspImageStoreCounter++;
        }
        pChData->nIspImageStoreRdmaCounter++;
        ISPMID_DBG("[R1] VpeCmdQ = %p, (0x%x, 0x%x)\n", g_tIspMidHandler.pCurMhalCmdQ, pChData->nIspImageStoreCounter, pChData->nIspImageStoreRdmaCounter);
    }
    else if (pChData->nIspImageStoreCounter)
    {
        if (pCmdqIF)
        {
            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIF;
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
            DrvIsp_ClrCmdqIrq(hIsp, 0x100);
            CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_RDMA1_DONE);
            DrvIsp_ClrCmdqIrq(hIsp, 0x100);
            DrvIsp_RawFetchPitchAddrConfig(hIsp, 1, g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, g_tIspMidHandler.tP1Buf.nMiuAddr, 1, g_tIspMidHandler.nP1HdrRingHeight, g_tIspMidHandler.tP1Buf.nPitch, 0);
            DrvIsp_SetDebugFenceID(hIsp, 5, 0);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_RDMA1_DONE, NULL, NULL);
        pChData->nIspImageStoreCounter++;
        pChData->nIspImageStoreRdmaCounter++;
        ISPMID_DBG("[R2] VpeCmdQ = %p, (0x%x, 0x%x)\n", g_tIspMidHandler.pCurMhalCmdQ, pChData->nIspImageStoreCounter, pChData->nIspImageStoreRdmaCounter);
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

void CameraIsp_CaptureHdrRawWdmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (IspMidChData_t *)pData;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIFOld;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 0x2506);
        return;
    }

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pCmdqIFOld = g_tIspMidHandler.pCurMhalCmdQ;
    pCmdqIF = g_tIspMidHandler.pLocalMhalCmdQ;

    if (pChData->nIspImageStoreRdmaCounter == 0)
    {
        if (pChData->nCapHdrPipeBufMiuAddr)
        {
            if (pCmdqIF)
            {
                g_tIspMidHandler.pCurMhalCmdQ = pCmdqIF;
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
                DrvIsp_ClrCmdqIrq(hIsp, 0x80);
                CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_WDMA1_DONE);
                DrvIsp_ClrCmdqIrq(hIsp, 0x80);
                DrvIsp_RawStorePitchAddrConfig(hIsp, 1, 1, g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, pChData->nCapHdrPipeBufMiuAddr, 0, 1);
                DrvIsp_SetDebugFenceID(hIsp, 4, 0x55);
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;
            pChData->nIspImageStoreCounter |= 0x80000000;
            ISPMID_DBG("[W1] VpeCmdQ = %p, (0x%x, 0x%x)\n", g_tIspMidHandler.pCurMhalCmdQ, pChData->nIspImageStoreCounter, pChData->nIspImageStoreRdmaCounter);
        }
    }
    else if (pChData->nIspImageStoreRdmaCounter == 2)
    {
        if (pCmdqIF)
        {
            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIF;
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
            DrvIsp_ClrCmdqIrq(hIsp, 0x80);
            CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_WDMA1_DONE);
            DrvIsp_ClrCmdqIrq(hIsp, 0x80);
            DrvIsp_RawStorePitchAddrConfig(hIsp, 1, 1, g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, g_tIspMidHandler.tP1Buf.nMiuAddr, 1, 1);
            DrvIsp_SetDebugFenceID(hIsp, 4, 0);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;
        pChData->nIspImageStoreCounter &= 0x7FFFFFFF;
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA1_DONE, NULL, NULL);
        ISPMID_DBG("[W2] VpeCmdQ = %p, (0x%x, 0x%x)\n", g_tIspMidHandler.pCurMhalCmdQ, pChData->nIspImageStoreCounter, pChData->nIspImageStoreRdmaCounter);
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

int CameraIsp_CaptureHdrPipeRawImage(u32 u32nChannel, u32 u32Enable, u32 u32PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[u32nChannel];

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode) || (IspMid_IsFrameMode(pChData->eRunningMode) == 1))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 0x2550);
        return -1;
    }

    if ((pChData->tIspAttr.tCrop.w != u32Width) || (pChData->tIspAttr.tCrop.h != u32Height) || (pChData->tIspAttr.eIspDataPrecision != u32PixelDepth))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 0x2556);
        ISPMID_ERR("Input (w,h,d)=(%d,%d,%d), Ch (w,h,d)=(%d,%d,%d)\n", u32Width, u32Height, u32PixelDepth, pChData->tIspAttr.tCrop.w, pChData->tIspAttr.tCrop.h, pChData->tIspAttr.eIspDataPrecision);
        return -1;
    }

    if (u32Enable)
    {
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_RDMA1_DONE, CameraIsp_CaptureHdrRawRdmaDoneProc, pChData);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA1_DONE, CameraIsp_CaptureHdrRawWdmaDoneProc, pChData);
        pChData->nIspImageStoreCounter = 0;
        pChData->nIspImageStoreRdmaCounter = 0;
        pChData->nCapHdrPipeBufMiuAddr = (u32PhysicalAddress + 0xF) & 0x7FFFFFF0;
        ISPMID_DBG("[%s] width=%d, height=%d, depth=%d, addr=0x%x\n", __FUNCTION__, u32Width, u32Height, u32PixelDepth, pChData->nCapHdrPipeBufMiuAddr);
    }
    else
    {
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_RDMA1_DONE, NULL, NULL);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA1_DONE, NULL, NULL);
        pChData->nCapHdrPipeBufMiuAddr = 0;
        ISPMID_DBG("Disable HDR P1 Raw capture[0x%x][0x%x]\n", pChData->nIspImageStoreCounter, pChData->nIspImageStoreRdmaCounter);
    }

    return 0;
}

void CameraIsp_CaptureRawDmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (IspMidChData_t *)pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 0x2581);
        return;
    }

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
    if (pChData->nIspImageStoreCounter)
    {
        DrvIsp_RawStorePipeDisable(hIsp, 0);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
        ISPMID_DBG("[%s] Pipe0 DONE\n", __FUNCTION__);
    }
    if (g_tIspMidHandler.nCmdQBufMode)
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);

    ISPMID_DBG("[R]\n");
    pChData->nIspImageStoreCounter++;

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

int CameraIsp_CaptureRawImage(u32 u32nChannel, u32 u32Pipe, u32 u32PhysicalAddress)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[u32nChannel];

    if (!pChData || !pChData->bChEnabled || (IspMid_IsFrameMode(pChData->eRunningMode) == 1))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9638);
        return -1;
    }

    switch (u32Pipe)
    {
    case 0:
        CameraISP_ImageStoreEnable(u32nChannel, 1, u32PhysicalAddress, ((pChData->tIspAttr.u16InWidth + 3) >> 2) << 2, pChData->tIspAttr.u16InHeight, eRawStoreNode_P0HEAD);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA0_DONE, CameraIsp_CaptureRawDmaDoneProc, pChData);
        break;
    case 1:
        CameraIsp_CaptureHdrPipeRawImage(u32nChannel, 1, u32PhysicalAddress, pChData->tIspAttr.u16InWidth, pChData->tIspAttr.u16InHeight, pChData->tIspAttr.eIspDataPrecision);
        break;
    default:
        break;
    }

    return 0;
}

static void CameraCmdqRegWM(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask)
{
    MS_S32 nRet;

    nRet = g_tIspMidHandler.pCurMhalCmdQ->MHAL_CMDQ_WriteRegCmdqMask(g_tIspMidHandler.pCurMhalCmdQ, uRiuAddr, uVal, nMask);
    g_tIspMidHandler.u32CmdQWriteBufIndex++;
    if (nRet)
    {
        ISPMID_ERR("CmdQ CameraCmdqRegWM error %d\n", nRet);
    }
}

static void CameraCmdqRegW(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal)
{
    MS_S32 nRet;

    nRet = g_tIspMidHandler.pCurMhalCmdQ->MHAL_CMDQ_WriteRegCmdq(g_tIspMidHandler.pCurMhalCmdQ, uRiuAddr, uVal);
    g_tIspMidHandler.u32CmdQWriteBufIndex++;
    if (nRet)
    {
        ISPMID_ERR("CmdQ CameraCmdqRegW error %d\n", nRet);
    }
}

static unsigned int CameraCmdqRegWMaskMulti(struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size)
{
    {
        MS_U32 nRet;

        nRet = g_tIspMidHandler.pCurMhalCmdQ->MHAL_CMDQ_WriteRegCmdqMaskMulti(g_tIspMidHandler.pCurMhalCmdQ, (MHAL_CMDQ_MultiCmdBufMask_t *)pMultiCmdBufAddr, u16Size);
        g_tIspMidHandler.u32CmdQWriteBufIndex += u16Size;
        if (nRet != u16Size)
        {
            ISPMID_ERR("CmdQ CameraCmdqRegWMaskMulti error %d\n", nRet);
        }
        return nRet;
    }
}

static int CameraCmdqPollWait(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int uMask, unsigned int u32TimeNs)
{
    MS_S32 nRet;

    nRet = g_tIspMidHandler.pCurMhalCmdQ->MHAL_CMDQ_CmdqPollRegBits(g_tIspMidHandler.pCurMhalCmdQ, uRiuAddr, uVal, uMask, 1);
    if (nRet)
    {
        ISPMID_ERR("CmdQ CameraCmdqRegW error %d\n", nRet);
    }

    return nRet;
}

static void CameraCmdqCmdDelay(struct IspCmdqIf_t *pThis, unsigned int uTimeNs)
{
    MS_S32 nRet;

    nRet = g_tIspMidHandler.pCurMhalCmdQ->MHAL_CMDQ_CmdDelay(g_tIspMidHandler.pCurMhalCmdQ, uTimeNs);
    if (nRet)
    {
        ISPMID_ERR("CameraCmdqCmdDelay error %d\n", nRet);
    }
}

static void CameraCmdqBufModeRegWM(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask)
{
    u32 uVar1;
    u32 uVar2;
    int iVar3;

    if (g_tIspMidHandler.hCmdQBufPoolHandler != (BufPoolHandle)0x0)
    {
        if (g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] < g_tIspMidHandler.u32CmdQBufPoolMaxSize >> 3)
        {
            uVar1 = BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler [g_tIspMidHandler.u32CmdQBufWritePtr]);
            uVar2 = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
            *(u32 *)(uVar1 + uVar2 * 8) = uRiuAddr;
            iVar3 = uVar1 + uVar2 * 8;
            *(u16 *)(iVar3 + 4) = uVal;
            *(u16 *)(iVar3 + 6) = nMask;
            uVar2 = g_tIspMidHandler.u32CmdQBufWritePtr;
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] + 1;
            g_tIspMidHandler.bCmdQBufdirty[uVar2] = 1;
        }
        else
        {
            uVar1 = IspLogGetEn();
            if (uVar1 & 0x2)
            {
                CamOsPrintf("[%s] CmdQ buffer write overflow!!!\n","CameraCmdqBufModeRegWM");
                return;
            }
        }
    }
}

static void CameraCmdqBufModeRegW(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal)
{
    u32 uVar1;
    u32 uVar2;
    int iVar3;

    if (g_tIspMidHandler.hCmdQBufPoolHandler != (BufPoolHandle)0x0)
    {
        if (g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] < g_tIspMidHandler.u32CmdQBufPoolMaxSize >> 3)
        {
            uVar1 = BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler [g_tIspMidHandler.u32CmdQBufWritePtr]);
            uVar2 = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
            *(u32 *)(uVar1 + uVar2 * 8) = uRiuAddr;
            iVar3 = uVar1 + uVar2 * 8;
            *(u16 *)(iVar3 + 4) = uVal;
            *(u16 *)(iVar3 + 6) = 0xffff;
            uVar2 = g_tIspMidHandler.u32CmdQBufWritePtr;
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] + 1;
            g_tIspMidHandler.bCmdQBufdirty[uVar2] = 1;
        }
        else
        {
            uVar1 = IspLogGetEn();
            if (uVar1 & 0x2)
            {
                CamOsPrintf("[%s] CmdQ buffer write overflow!!!\n","CameraCmdqBufModeRegW");
                return;
            }
        }
    }
}

static unsigned int CameraCmdqBufModeRegWMaskMulti(struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBuf;
    u32 u32BufIndex;

    if (g_tIspMidHandler.hCmdQBufPoolHandler)
    {
        if ((g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] + u16Size) < (g_tIspMidHandler.u32CmdQBufPoolMaxSize / sizeof(MHAL_CMDQ_MultiCmdBufMask_t)))
        {
            pCmdQBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr]);
            u32BufIndex = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
            memcpy(&pCmdQBuf[u32BufIndex], pMultiCmdBufAddr, u16Size * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] += u16Size;
            g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 1;
        }
        else
        {
            ISPMID_ERR("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
        }
    }

    return 0;
}

int CameraIspAddCmdqWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdqIF, IspCmdqIrqEvent_e eIrqEvent)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int nIspCmdqTrigBusId = DrvIsp_GetIspCmdqTrigBusId(hIsp, eIrqEvent);

    if (nIspCmdqTrigBusId == -1)
        nIspCmdqTrigBusId = E_MHAL_CMDQEVE_ISP_TRIG;

    DrvIsp_ForceCmdqIrq(hIsp, eIrqEvent, 0);
    DrvIsp_MaskCmdqIrq(hIsp, eIrqEvent, 0);
    pCmdqIF->MHAL_CMDQ_CmdqAddWaitEventCmd(pCmdqIF, nIspCmdqTrigBusId);
    DrvIsp_ForceCmdqIrq(hIsp, eIrqEvent, 0);
    DrvIsp_MaskCmdqIrq(hIsp, eIrqEvent, 1);

    return 0;
}

void CameraIspChangeCmdqIfCallBack(IspCmdqIfCbMode_e eIspCmdqIfCbMode)
{
    if (eIspCmdqIfCbMode == E_ISP_CMDQIF_CB_NULL)
    {
        memset(&g_tIspMidHandler.tIspCmdQ, 0, sizeof(IspCmdqIf_t));
        CameraChangeIspRegCmdqIF(NULL);
    }
    else if (eIspCmdqIfCbMode == E_ISP_CMDQIF_CB_CMDQ_MODE)
    {
        g_tIspMidHandler.tIspCmdQ.RegW = CameraCmdqRegW;
        g_tIspMidHandler.tIspCmdQ.RegWM = CameraCmdqRegWM;
        g_tIspMidHandler.tIspCmdQ.RegWMaskMulti = CameraCmdqRegWMaskMulti;
        g_tIspMidHandler.tIspCmdQ.RegPollWait = CameraCmdqPollWait;
        g_tIspMidHandler.tIspCmdQ.CmdDelay = CameraCmdqCmdDelay;
        CameraChangeIspRegCmdqIF(&g_tIspMidHandler.tIspCmdQ);
    }
    else
    {
        g_tIspMidHandler.tIspCmdQ.RegW = CameraCmdqBufModeRegW;
        g_tIspMidHandler.tIspCmdQ.RegWM = CameraCmdqBufModeRegWM;
        g_tIspMidHandler.tIspCmdQ.RegWMaskMulti = CameraCmdqBufModeRegWMaskMulti;
        g_tIspMidHandler.tIspCmdQ.RegPollWait = NULL;
        g_tIspMidHandler.tIspCmdQ.CmdDelay = NULL;
        CameraChangeIspRegCmdqIF(&g_tIspMidHandler.tIspCmdQ);
    }
}

IspCmdqIf_t *CameraChangeIspRegCmdqIF(IspCmdqIf_t *pNew)
{
    return DrvIsp_ChangeCmdqIF(DrvIsp_GetHandle(), pNew);
}


MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(MHAL_CMDQ_CmdqInterface_t *pNew, u8 bCmdQBufEn)
{
    MHAL_CMDQ_CmdqInterface_t *pOld = g_tIspMidHandler.pCurMhalCmdQ;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    g_tIspMidHandler.pCurMhalCmdQ = pNew;
    g_tIspMidHandler.nCmdQBufMode = bCmdQBufEn;

    if (bCmdQBufEn)
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
    else if (pNew)
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
    else
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return pOld;
}

int CameraCmdqGetCmdqService(void)
{
    int sRet = 0;

    if (g_tIspMidHandler.pLocalMhalCmdQ == NULL)
    {
        MHAL_CMDQ_BufDescript_t tCmdqBufDesp;

        memset(&tCmdqBufDesp, 0, sizeof(MHAL_CMDQ_BufDescript_t));

        tCmdqBufDesp.u32CmdqBufSizeAlign = 32;
        tCmdqBufDesp.u32CmdqBufSize = DrvIsp_GetCmdqBuffSizePerFrame() * 4;
        tCmdqBufDesp.u32MloadBufSize = 0;
        tCmdqBufDesp.u16MloadBufSizeAlign = 0;

        g_IspLoaclMhalCmdqAvailableID = MHAL_CMDQ_GetFreeId();
        g_tIspMidHandler.pLocalMhalCmdQ = MHAL_CMDQ_GetSysCmdqService(g_IspLoaclMhalCmdqAvailableID, &tCmdqBufDesp, 0);
        if (g_tIspMidHandler.pLocalMhalCmdQ == NULL)
        {
            ISPMID_ERR("[%s] Error, Can't get CmdQ Service!! CmdQ ID = %d\n", __FUNCTION__, g_IspLoaclMhalCmdqAvailableID);
            CamOsPanic("BUG_ON!! Can't get CmdQ Service for ISP!!");
            return -1;
        }

        ISPMID_DBG("CmdQ Free ID = %d, IspLocalCmdQHnd = 0x%x\n", g_IspLoaclMhalCmdqAvailableID, (u32)g_tIspMidHandler.pLocalMhalCmdQ);
    }

    return sRet;
}

void CameraCmdqReleaseCmdqService(void)
{
    if (g_tIspMidHandler.pLocalMhalCmdQ)
    {
        MHAL_CMDQ_ReleaseSysCmdqService(g_IspLoaclMhalCmdqAvailableID);
        MHAL_CMDQ_ReleaseId(g_IspLoaclMhalCmdqAvailableID);
        g_tIspMidHandler.pLocalMhalCmdQ = NULL;
        g_IspLoaclMhalCmdqAvailableID = -1;
    }
}

int CameraIspCmdqBuffer_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    u8 uVar1;
    u32 nBufSize;
    u32 uVar2;
    BufHandle pvVar3;
    u32 uVar4;
    ISP_DRV_HANDLE handle;
    char *pcVar5;
    int iVar6;
    u32 nReqSize;
    BufHandle *ppvVar7;
    MS_BOOL *pMVar8;
    u32 local_34;
    void *local_30;
    u32 local_2c[2];

    local_34 = 0;
    local_30 = NULL;
    local_2c[0] = 0;
    if ((((pOpenAttr != NULL) && (pChData != NULL)) && (g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr == 0)) && (g_tIspMidHandler.hCmdQBufPoolHandler == (BufPoolHandle)0x0))
    {
        nBufSize = DrvIsp_GetCmdqBuffSizePerFrame();
        nReqSize = nBufSize << 1;
        uVar2 = CameraAllocDmaBuffer (pOpenAttr->ptMemAlloc,"ISP_CMDQ",nReqSize,&local_34,(u32 *)&local_30,local_2c ,1);
        if (uVar2 == 0)
        {
            memset(local_30,0,nReqSize);
            g_tIspMidHandler.tCmdQBufPoolInfo.nPhysAddr = local_34;
            g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr = local_2c[0];
            g_tIspMidHandler.tCmdQBufPoolInfo.nVirt = (u32)local_30;
            g_tIspMidHandler.tCmdQBufPoolInfo.nWidth = uVar2;
            g_tIspMidHandler.tCmdQBufPoolInfo.nHeight = uVar2;
            g_tIspMidHandler.tCmdQBufPoolInfo.nPitch = uVar2;
            g_tIspMidHandler.tCmdQBufPoolInfo.nBufSize = nReqSize;
            g_tIspMidHandler.hCmdQBufPoolHandler = BufPoolInit(2,nBufSize,local_34,(u32)local_30,local_2c[0]);
            if (g_tIspMidHandler.hCmdQBufPoolHandler != (BufPoolHandle)0x0)
            {
                g_tIspMidHandler.u32CmdQBufWritePtr = 1;
                iVar6 = 0;
                ppvVar7 = g_tIspMidHandler.hRefCmdQBufHandler;
                pMVar8 = g_tIspMidHandler.bCmdQBufdirty;
                g_tIspMidHandler.u32CmdQBufPoolMaxSize = nBufSize;
                while( true )
                {
                    pvVar3 = BufPoolGet(g_tIspMidHandler.hCmdQBufPoolHandler);
                    *ppvVar7 = pvVar3;
                    *pMVar8 = 0;
                    ppvVar7[3] = (BufHandle)0x0;
                    uVar4 = IspLogGetEn();
                    if (uVar4 & 0x8)
                    {
                        pvVar3 = *ppvVar7;
                        uVar4 = BufGetVirtAddr(pvVar3);
                        CamOsPrintf("[%s]WrPtr:%d, Ref:0x%x, BufVir:0x%x\n","CameraIspCmdqBuffer_Init",iVar6, pvVar3,uVar4);
                    }
                    if (iVar6 == 1) break;
                    iVar6 = 1;
                    ppvVar7 = ppvVar7 + 1;
                    pMVar8 = pMVar8 + 1;
                }
                uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
                if (uVar1 != 0)
                {
                    return 0;
                }
                handle = DrvIsp_GetHandle();
                DrvIsp_ForceCmdqIrq(handle,1,0);
                DrvIsp_ForceCmdqIrq(handle,4,0);
                DrvIsp_ClrCmdqIrq(handle,1);
                DrvIsp_ClrCmdqIrq(handle,4);
                DrvIsp_MaskCmdqIrq(handle,1,0);
                CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
                CameraChangeMhalCmdqIF(NULL,1);
                CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
                gu16CmdIspDmaFenceId = 0;
                gu16CmdIspIdleFenceId = gu16CmdIspDmaFenceId;
                uVar4 = IspLogGetEn();
                if (!(uVar4 & 0x8))
                {
                    return 0;
                }
                CamOsPrintf("====== [%s] SUCCESS ======\n\n","CameraIspCmdqBuffer_Init");
                return 0;
            }
            pcVar5 = "CameraIspCmdqBuffer_Init Fail by BufPoolInit is NULL; BUG_ON(1)";
            g_tIspMidHandler.hCmdQBufPoolHandler = (BufPoolHandle)0x0;
        }
        else
        {
            memset(&g_tIspMidHandler.tCmdQBufPoolInfo,0,0x1c);
            pcVar5 = "CameraIspCmdqBuffer_Init Fail by Memory allocate is FAIL; BUG_ON(1)";
        }
        CamOsPanic(pcVar5);
    }
    return -1;
}

int CameraIspCmdqBuffer_DeInit(IspMidChData_t *pChData)
{
    u8 uVar1;
    int iVar2;
    ISP_DRV_HANDLE handle;
    u32 uVar3;

    if (pChData == NULL)
    {
        iVar2 = -1;
    }
    else
    {
        if (g_tIspMidHandler.hCmdQBufPoolHandler != (BufPoolHandle)0x0)
        {
            BufPoolRelease(g_tIspMidHandler.hCmdQBufPoolHandler);
            g_tIspMidHandler.hCmdQBufPoolHandler = (BufPoolHandle)0x0;
        }
        if (g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr != 0)
        {
            CameraFreeDmaBuffer(g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr, g_tIspMidHandler.tCmdQBufPoolInfo.nVirt, g_tIspMidHandler.tCmdQBufPoolInfo.nBufSize);
            memset(&g_tIspMidHandler.tCmdQBufPoolInfo,0,0x1c);
        }
        uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
        if (uVar1 == 0)
        {
            handle = DrvIsp_GetHandle();
            DrvIsp_ForceCmdqIrq(handle,1,0);
            DrvIsp_ForceCmdqIrq(handle,4,0);
            DrvIsp_ClrCmdqIrq(handle,1);
            DrvIsp_ClrCmdqIrq(handle,4);
            DrvIsp_MaskCmdqIrq(handle,1,1);
            CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
            CameraChangeMhalCmdqIF(NULL,0);
            CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
            uVar3 = IspLogGetEn();
            if (uVar3 & 0x8)
            {
                CamOsPrintf("\n====== [%s] SUCCESS ======\n","CameraIspCmdqBuffer_DeInit");
            }
        }
        iVar2 = 0;
    }
    return iVar2;
}

int CameraIspCmdqBuffer_GetNextWrBufPtr(IspMidChData_t *pChData)
{
    BufHandle pNextWrBufPtr;
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBufOld = NULL, *pCmdQBufNew;
    u32 u32NumOfWrBuf = 0;

    if (!pChData || !g_tIspMidHandler.hCmdQBufPoolHandler)
        return -1;

    if ((g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] == 1) && g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr])
    {
        ISPMID_INFO("[%d] %d\n", g_tIspMidHandler.u32CmdQBufWritePtr, g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr]);
        pCmdQBufOld = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr]);
        u32NumOfWrBuf = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
    }

    g_tIspMidHandler.u32CmdQBufWritePtr = (g_tIspMidHandler.u32CmdQBufWritePtr + 1) % 2;

    pNextWrBufPtr = BufPoolGet(g_tIspMidHandler.hCmdQBufPoolHandler);
    if (pNextWrBufPtr)
    {
        g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr] = pNextWrBufPtr;
    }
    else
    {
        BufPoolPut(g_tIspMidHandler.hCmdQBufPoolHandler, g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr]);
        g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr] = BufPoolGet(g_tIspMidHandler.hCmdQBufPoolHandler);
        if (!g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr])
            return -1;
    }

    g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 0;
    g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] = 0;

    pCmdQBufNew = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr]);

    if (u32NumOfWrBuf && pCmdQBufOld && pCmdQBufNew)
    {
        memcpy(pCmdQBufNew, pCmdQBufOld, u32NumOfWrBuf * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));
        g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 1;
        g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] += u32NumOfWrBuf;
    }

    return 0;
}

int CameraIspCmdqBuffer_FinishBufferWrite(IspMidChData_t *pChData)
{
    struct MHAL_CMDQ_CmdqInterface_s *pMVar1;
    struct MHAL_CMDQ_CmdqInterface_s *pCmdqIF;
    u32 uVar2;
    u8 uVar3;
    MS_BOOL MVar4;
    u16 uVar5;
    ISP_DRV_HANDLE handle;
    int iVar6;
    MHAL_CMDQ_MultiCmdBufMask_t *pMVar7;
    u32 uVar8;
    u32 uVar9;
    MS_U32 (*p_Var10)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MultiCmdBufMask_t *, MS_U16);
    IspCmdqIfCbMode_e eIspCmdqIfCbMode;

    if ((pChData == NULL) || (g_tIspMidHandler.hCmdQBufPoolHandler == (BufPoolHandle)0x0))
    {
        iVar6 = -1;
        uVar8 = g_tIspMidHandler.u32CmdQBufMaxWrSize;
    }
    else
    {
        uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
        uVar2 = g_tIspMidHandler.u32CmdQBufWritePtr;
        pMVar1 = g_tIspMidHandler.pCurMhalCmdQ;
        if (uVar3 == 0)
        {
            if (g_tIspMidHandler.pLocalMhalCmdQ == NULL)
            {
                uVar8 = g_tIspMidHandler.u32CmdQBufWritePtr + 1;
                g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 1;
                g_tIspMidHandler.bCmdQBufdirty[uVar8 & 1] = 0;
                uVar8 = IspLogGetEn();
                if (uVar8 & 0x8)
                {
                    CamOsPrintf("Dirty->[%d]\n",g_tIspMidHandler.u32CmdQBufWritePtr);
                }
                iVar6 = 0;
                uVar8 = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
                if (g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] < g_tIspMidHandler.u32CmdQBufMaxWrSize)
                {
                    uVar8 = g_tIspMidHandler.u32CmdQBufMaxWrSize;
                }
            }
            else
            {
                handle = DrvIsp_GetHandle();
                uVar2 = g_tIspMidHandler.u32CmdQBufWritePtr;
                pCmdqIF = g_tIspMidHandler.pLocalMhalCmdQ;
                pMVar1 = g_tIspMidHandler.pCurMhalCmdQ;
                g_tIspMidHandler.pCurMhalCmdQ = g_tIspMidHandler.pLocalMhalCmdQ;
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
                iVar6 = DrvIsp_IsExtWdma420();
                if ((iVar6 == 0) || (MVar4 = DrvIsp_IsExtWdmaActEnable(handle), MVar4 == 0))
                {
                    DrvIsp_ClrCmdqIrq(handle,1);
                    CameraIspAddCmdqWaitEventCmd(pCmdqIF,E_ISP_CMDQ_IRQ_IDLE);
                    DrvIsp_ClrCmdqIrq(handle,1);
                }
                else
                {
                    CameraIspAddCmdqWaitEventCmd(pCmdqIF,E_ISP_CMDQ_IRQ_DMA420_DONE);
                    DrvIsp_ClrCmdqIrq(handle,4);
                    DrvIsp_PollCmdqIrq(handle,0x10,1000000000);
                }
                DrvIsp_MaskCmdqIrq(handle,4,0);
                p_Var10 = pCmdqIF->MHAL_CMDQ_WriteRegCmdqMaskMulti;
                pMVar7 = (MHAL_CMDQ_MultiCmdBufMask_t *) BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[uVar2]);
                (*p_Var10)(pCmdqIF,pMVar7,(MS_U16)g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2]);
                gu16CmdIspIdleFenceId = gu16CmdIspIdleFenceId + 1;
                DrvIsp_SetDebugFenceID(handle,2,gu16CmdIspIdleFenceId);
                (*pCmdqIF->MHAL_CMDQ_KickOffCmdq)(pCmdqIF);
                uVar5 = DrvIsp_GetDebugFenceID(handle,2);
                eIspCmdqIfCbMode = (IspCmdqIfCbMode_e)uVar5;
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
                g_tIspMidHandler.bCmdQBufdirty[uVar2] = 0;
                g_tIspMidHandler.pCurMhalCmdQ = pMVar1;
                uVar8 = IspLogGetEn();
                if (uVar8 & 0x8)
                {
                    CamOsPrintf("[ISP][%d]WrSize = %d, F0: (%u , %u), diff=%u\n",uVar2, g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2],(u32)gu16CmdIspIdleFenceId, eIspCmdqIfCbMode,gu16CmdIspIdleFenceId - eIspCmdqIfCbMode);
                }
                iVar6 = 0;
                uVar9 = g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2];
                g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2] = 0;
                uVar8 = g_tIspMidHandler.u32CmdQBufMaxWrSize;
                if (g_tIspMidHandler.u32CmdQBufMaxWrSize < uVar9)
                {
                    uVar8 = uVar9;
                }
            }
        }
        else
        {
            p_Var10 = (g_tIspMidHandler.pCurMhalCmdQ)->MHAL_CMDQ_WriteRegCmdqMaskMulti;
            pMVar7 = (MHAL_CMDQ_MultiCmdBufMask_t *) BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler [g_tIspMidHandler.u32CmdQBufWritePtr]);
            (*p_Var10)(pMVar1,pMVar7,(MS_U16)g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2]);
            uVar9 = g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2];
            iVar6 = 0;
            g_tIspMidHandler.bCmdQBufdirty[uVar2] = 0;
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2] = 0;
            uVar8 = g_tIspMidHandler.u32CmdQBufMaxWrSize;
            if (g_tIspMidHandler.u32CmdQBufMaxWrSize < uVar9)
            {
                uVar8 = uVar9;
            }
        }
    }
    g_tIspMidHandler.u32CmdQBufMaxWrSize = uVar8;
    return iVar6;
}

int CameraIspCmdqBuffer_Process(IspMidChData_t *pChData)
{
    return 0;
}

int CameraIspCmdqBuffer_CleanCmdq(void)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler.pLocalMhalCmdQ;
    MS_BOOL bCmdqEmptyIdle = 0;

    if (pCmdqIF)
    {
        DrvIsp_ResetIp(hIsp, 1);
        pCmdqIF->MHAL_CMDQ_ClearTriggerEvent(pCmdqIF);
        pCmdqIF->MHAL_CMDQ_CmdqAbortBuffer(pCmdqIF);
        pCmdqIF->MHAL_CMDQ_IsCmdqEmptyIdle(pCmdqIF, &bCmdqEmptyIdle);
        ISPMID_INFO("Reset Cmdq engine, CmdqEmptyIdle = %d\n", bCmdqEmptyIdle);
        if (!bCmdqEmptyIdle)
        {
            ISPMID_DBG("[ISP CMDQ Warning] CmdqEmptyIdle NOT READY!!!!!!\n");
        }
        if (pCmdqIF->MHAL_CMDQ_CmdqResetEngine(pCmdqIF))
        {
            ISPMID_ERR("[%s] Reset Cmdq Fail\n", __FUNCTION__);
        }
        pCmdqIF->MHAL_CMDQ_ClearTriggerEvent(pCmdqIF);
    }

    return 0;
}

void CameraOS_MutexLock(void)
{
    if (g_Ispmid_globallock_Inited)
        CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
}

void CameraOS_MutexUnlock(void)
{
    if (g_Ispmid_globallock_Inited)
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

void IspMidEarlyInit(void)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;

    memset(&g_tIspMidHandler,0,0x9ec);
    CamOsMutexInit(&g_tIspMidHandler.tGlobalLock);
    g_Ispmid_globallock_Inited = 1;
    g_tIspMidHandler.tMemAlloc.alloc = CameraMemAlloc;
    g_tIspMidHandler.tMemAlloc.free = CameraMemFree;
    g_tIspMidHandler.tMemAlloc.map = CameraMemMap;
    g_tIspMidHandler.tMemAlloc.unmap = CameraMemUnmap;
    g_tIspMidHandler.tMemAlloc.flush_cache = CameraFlushCache;
    g_tIspMidHandler.nCtrlFlag[0] = 0x7f;
    g_tIspMidHandler.nCtrlFlag[1] = 0x7f;
    g_tIspMidHandler.nCtrlFlag[2] = 0x7f;
    g_tIspMidHandler.nCtrlFlag[3] = 0x7f;
    handle = DrvIsp_GetHandle();
    g_tIspMidHandler.hProcFrameQueue = IspFrameCtxtRingBufCreate(0x48,0x18);
    IspMidThreadWqInit(&g_tIspMidHandler.tSensorWorkQ);
    DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_OUT_DMA_DONE,(DrvIspCallback)0x0,NULL);
    DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_RDMA1_DONE,(DrvIspCallback)0x0,NULL);
    DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT,(DrvIspCallback)0x0,NULL);
    DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_WDMA0_DONE,(DrvIspCallback)0x0,NULL);
    DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_WDMA1_DONE,(DrvIspCallback)0x0,NULL);
    DrvIsp_PowerOff(handle,0);
    CamOsDramInfo(&g_ChipInfo.tDramInfo);
    g_ChipInfo.u32ChipId = CamOsChipId();
    g_ChipInfo.u32ChipRevision = CamOsChipRevision();
    g_ChipInfo.u16ResolutionId = DrvIsp_ReadResolutionId();
    uVar1 = IspLogGetEn();
    if (uVar1 & 0x8)
    {
        CamOsPrintf("DRAM Info:  Size %d    Type %d    Bus %d\n",g_ChipInfo.tDramInfo.nBytes, g_ChipInfo.tDramInfo.nType,g_ChipInfo.tDramInfo.nBusWidth);
    }
    uVar1 = IspLogGetEn();
    if (uVar1 & 0x8)
    {
        CamOsPrintf("Chip ID: 0x%X    Revision: 0x%X\n",g_ChipInfo.u32ChipId,g_ChipInfo.u32ChipRevision) ;
    }
    uVar1 = IspLogGetEn();
    if (uVar1 & 0x8)
    {
        CamOsPrintf("Resolution ID: 0x%X\n",g_ChipInfo.u16ResolutionId);
        return;
    }
}

void CameraFinalRelease(void)
{
    IspFrameCtxtRingBufRelease(g_tIspMidHandler.hProcFrameQueue);
    IspMidThreadWqDeinit(&g_tIspMidHandler.tSensorWorkQ);
    CamOsMutexDestroy(&g_tIspMidHandler.tGlobalLock);
    g_Ispmid_globallock_Inited = 0;
}

int CameraDebugShowInfo(u32 nCh, char *sBuf, u32 nMaxLen)
{
    char *sStr = sBuf;
    int iFilled = 0;
    IspMidChDbgInfo_t *pInfo;
    u32 nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter();

    if ((nCurChDataOpenedCounter == 0) || (nCurChDataOpenedCounter > 4))
    {
        return 0;
    }

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "Build Info\t: [%s] [%s]\n", "Jun  7 2022", "09:51:16");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "ChipRev: %d, Bus: %d, ResId: %d\n", g_ChipInfo.u32ChipRevision, g_ChipInfo.tDramInfo.nBusWidth, g_ChipInfo.u16ResolutionId);
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "Total ISP process channel num : %d\n", nCurChDataOpenedCounter);
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " =============================================================================================================\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "  Ch  InW  InH Mod HDR 3DNR Rot Fmt BayID RGBIR SnrID ShDly GnDly ShDiff GnDiff CtrlFlag Cus3A  nFrmCnt MaxUse\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " -------------------------------------------------------------------------------------------------------------\n");

    for (nCh = 0; nCh < 4; nCh++)
    {
        IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

        if (pChData && pChData->bChEnabled)
        {
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled,
                                     "  %2d %4d %4d   %d   %d    %d   %d  %2d     %d     %d 0x%03x     %d     %d      %d      %d     0x%02x  0x%02x %8lld      %d\n",
                                     nCh,
                                     pChData->tIspAttr.tCrop.w,
                                     pChData->tIspAttr.tCrop.h,
                                     pChData->tIspAttr.eMode,
                                     pChData->tIspAttr.eHdrType,
                                     pChData->n3DnrLevel,
                                     pChData->tIspAttr.eIspRotType,
                                     pChData->tIspAttr.eIspDataPrecision,
                                     pChData->tIspAttr.eSnrBayerID,
                                     pChData->tIspAttr.eSnrRgbIrId,
                                     pChData->nSensorID & 0xFFF,
                                     pChData->tSrInfo.nAEShutterDelay,
                                     pChData->tSrInfo.nAEGainDelay,
                                     pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff,
                                     pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff,
                                     pChData->nCtrlFlag,
                                     pChData->nFlagCus3A,
                                     pChData->nFrameCount,
                                     BufPoolGetMaxUsed(pChData->hHwStatisticsBufPoolHandler));
        }
    }

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " =============================================================================================================\n");

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "\n =========================================================================================================================================\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "  Ch fps   VifCnt(done)  MetaFID(done)   CtxCnt  IQFsCnt(Lost)  IQFeCnt(Lost)  FDIrqCnt Time(SW) Time(HW)  FenceID MLost StatsPut StatsGet\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " -----------------------------------------------------------------------------------------------------------------------------------------\n");

    for (nCh = 0; nCh < 4; nCh++)
    {
        IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

        if (pChData && pChData->bChEnabled && pChData->tIspAttr.bIsFrameMode)
        {
            pInfo = &pChData->tDbgInfo;
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled,
                                     "  %2d  %2d %8lld(%4d) %8lld(%4d) %8d %8d(%4d) %8d(%4d)  %8d     %4d    %5d %8d  %4d %8d %8d\n",
                                     nCh,
                                     pChData->fps,
                                     pChData->u64CurVifFrameCnt,
                                     (u32)pChData->nLast3ASensorFID % 10000,
                                     pChData->u64CtxProcFrameID,
                                     (u32)pChData->u64FDProcFrameID % 10000,
                                     pChData->u32CurFrameCnt,
                                     pChData->u32ApplyIQFsCnt,
                                     pChData->u32ApplyIQFsLostCnt,
                                     pChData->u32ApplyIQFeCnt,
                                     pChData->u32ApplyIQFeLostCnt,
                                     DrvIsp_GetFrameDoneIrqsCnt(nCh),
                                     pChData->u32SwProcTime,
                                     pChData->u32HwProcTime * 100,
                                     pChData->u32RdmaFenceId,
                                     pChData->u32MloadLostCnt,
                                     pInfo->nStatistBufGetCnt % 10000,
                                     pInfo->nStatistBufPutCnt % 10000);
        }
    }

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " =========================================================================================================================================\n");

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "MaxCmdQWr\t: %d\n", g_tIspMidHandler.u32CmdQBufMaxWrSize);

    if (g_tIspMidHandler.pChData[0])
    {
        if (!g_tIspMidHandler.pChData[0]->tIspAttr.bIsFrameMode)
        {
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "ISP Fence(Done)\t: %u(%u)\n", gu16CmdIspIdleFenceId, DrvIsp_GetDebugFenceID(DrvIsp_GetHandle(), 2));
            if (g_nIspSkipFuncFlag & 0x8)
            {
                unsigned int i, j;
                MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBuf;

                for (i = 0; i < 2; i++)
                {
                    pCmdQBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[i]);
                    for (j = 0; j < 50; j++)
                    {
                        iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "CmdQBuf\t: %u 0x%x, %d\n", j, pCmdQBuf[j].u32RegAddr, pCmdQBuf[j].u16RegValue);
                    }
                }
            }
        }
        else
        {
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "RDMA Fence(Done): %u(%u)\n", (u16)g_tIspMidHandler.nRdmaFenceID, DrvIsp_GetRdmaFenceID(DrvIsp_GetHandle(), ISP_DMA_PIPE0));
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "RDMA debug ID\t: 0x%04x\n", DrvIsp_GetRdmaFenceID(DrvIsp_GetHandle(), ISP_DMA_PIPE1));
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "FDProcCount\t: %u\n", g_tIspMidHandler.nFrameDoneProcFrameModeCounter);
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "LastRdmaFID\t: %u\n", (u16)g_tIspMidHandler.nFDLastRdmaFenceID);
        }

        pInfo = &g_tIspMidHandler.pChData[0]->tDbgInfo;
        iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "AWB\t\t: R=%u, GR=%u, GB=%u, B=%u \n", pInfo->nAwbR, pInfo->nAwbGR, pInfo->nAwbGB, pInfo->nAwbB);
    }

    sStr[iFilled] = 0;

    return iFilled;
}

void CameraDebugSetSensorFPS(int nCh, unsigned int nFps)
{
    if (!(g_nIspSkipFuncFlag & 0x1))
    {
        DrvSensorSetFPS(nCh, nFps);
        DrvSensorAeNotify(nCh, SENSOR_FRAME_ACTIVE);
    }
}

MLOAD_HANDLE CameraDebugGetMloadHandle(void)
{
    return g_tIspMidHandler.pChData[0]->hMload;
}

void CameraDebugSetControlFlag(int nCh, u32 nItem, unsigned char bEn)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

    if (!pChData)
    {
        if (bEn)
            g_tIspMidHandler.nCtrlFlag[nCh] |= (1 << nItem);
        else
            g_tIspMidHandler.nCtrlFlag[nCh] &= ~(1 << nItem);

        g_tIspMidHandler.nCtrlFlag[nCh] |= 0x80000000;
    }
    else
    {
        if (bEn)
            pChData->nCtrlFlag |= (1 << nItem);
        else
            pChData->nCtrlFlag &= ~(1 << nItem);
    }
}

void CameraDebugAE(int nCh, int cmd, int val)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    MS_S32 *pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pChData);
        return;
    }

    pData = (MS_S32 *)&pChData->tAe.tAeDbg;
    if ((cmd * sizeof(MS_S32)) < sizeof(AEDEBUG_t))
        pData[cmd] = val;
    else
        ISPMID_DBG("[DbgAE] cmd out of range!!\n");
}

void CameraDebugAWB(int nCh, int cmd, int val)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    MS_S32 *pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pChData);
        return;
    }

    pData = (MS_S32 *)&pChData->tAwb.tAwbDbg;
    if ((cmd * sizeof(MS_S32)) < sizeof(AWBDEBUG_t))
        pData[cmd] = val;
    else
        ISPMID_DBG("[DbgAWB] cmd out of range!!\n");
}

void CameraDebugAF(int nCh, int cmd, int val)
{
}

void CameraDebugIQ(int nCh, int cmd, int val)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    MS_S32 *pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pChData);
        return;
    }

    pData = (MS_S32 *)&pChData->tIq[pChData->ntIq_active_index].tIqDbg;
    if ((cmd * sizeof(MS_S32)) < sizeof(IQDEBUG_t))
        pData[cmd] = val;
    else
        ISPMID_DBG("[DbgIQ] cmd out of range!!\n");
}

unsigned int CameraIsp_ChDataOpenedCounter(void)
{
    unsigned int nTempCounter = 0;
    unsigned int nTempSerialCh;

    for (nTempSerialCh = 0; nTempSerialCh < 4; nTempSerialCh++)
    {
        if (g_tIspMidHandler.pChData[nTempSerialCh] && g_tIspMidHandler.pChData[nTempSerialCh]->bChEnabled)
            nTempCounter++;
    }

    return nTempCounter;
}

unsigned int CameraIsp_GetVifChBySensorId(IspMidChData_t *pChData)
{
    u8 nDevID = 0;
    u8 nVifCh = 0;
    unsigned int nCh;

    if (g_nIspSkipFuncFlag & 0x1)
        return 0;

    if (pChData->nSensorID < 4)
    {
        DrvVif_SNRPad2DevID(pChData->nSensorID, &nDevID, NULL);
        DrvVif_Dev2ChnID(nDevID, &nVifCh);
        nCh = nVifCh;
        if (IspMid_IsHdrDivideMode(pChData) && IspMid_IsHdrLefFrame(pChData) == 1)
            nCh += DrvIsp_Vif_GetHdrChOffset();
        return nCh;
    }

    return -1;
}

unsigned int CameraIsp_GetVifHdrChOffset(void)
{
    return DrvIsp_Vif_GetHdrChOffset();
}

unsigned int CameraIsp_VifCh2IspPipe(unsigned int nVifCh, IspMidChData_t *pChData)
{
    if (pChData && IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData))
        return DrvIsp_GetYuvPipeId();

    return 0;
}

int CameraIsp_CheckOpenAttrParamValid(CameraOpenAttr_t *pOpenAttr)
{
    MS_BOOL MVar1;
    u8 uVar2;
    u32 uVar3;
    u32 uVar4;
    int iVar5;
    CameraOpenAttr_t *pCVar6;
    u32 local_14[2];

    uVar4 = pOpenAttr->nSerialCh;
    local_14[0] = 0;
    if ((u32)(pOpenAttr->ePixelFmt + ~eCameraPixelFormat_Bayer16BPP) < 2)
    {
        pOpenAttr->n3DNRLevel = 0;
    }
    uVar3 = pOpenAttr->n3DNRLevel;
    if (1 < uVar3)
    {
        uVar3 = 2;
    }
    pOpenAttr->n3DNRLevel = uVar3;
    pCVar6 = pOpenAttr;
    MVar1 = DrvIsp_CheckLineBufferCapability(pOpenAttr->nCropWidth,local_14);
    if (MVar1 == 0)
    {
        uVar4 = IspLogGetEn();
        if (uVar4 & 0x2)
        {
            CamOsPrintf("[%s] Crop Width(%d) can\'t be larger than maximum line buffer width(%d)\n", "CameraIsp_CheckOpenAttrParamValid",pOpenAttr->nCropWidth,local_14[0]);
        }
        iVar5 = -1;
    }
    else
    {
        iVar5 = -1;
        if (uVar4 < 5)
        {
            iVar5 = 0;
        }
    }
    MVar1 = DrvIsp_CheckRotationCapability(pOpenAttr->eRotationType);
    if (MVar1 == 0)
    {
        uVar4 = IspLogGetEn();
        if (uVar4 & 0x2)
        {
            CamOsPrintf("[%s] Can\'t support rotation type: %d\n","CameraIsp_CheckOpenAttrParamValid", pOpenAttr->eRotationType);
        }
        iVar5 = -1;
    }
    MVar1 = DrvIsp_RotEngineIsEnable(pOpenAttr->eRotationType);
    if ((MVar1 != 0) && (pOpenAttr->n3DNRLevel == 0))
    {
        uVar4 = IspLogGetEn();
        if (uVar4 & 0x2)
        {
            CamOsPrintf("[%s] 3DNR level must be larger than 0 while rotation enable. n3DNRLevel = %d, eRotationType = %d\n" ,"CameraIsp_CheckOpenAttrParamValid",pOpenAttr->n3DNRLevel, pOpenAttr->eRotationType);
        }
        iVar5 = -1;
    }
    MVar1 = DrvIsp_CheckHdrCapability();
    if ((MVar1 == 0) && (uVar2 = IspMid_IsEnableHdrPipe(pOpenAttr->eMode), uVar2 != 0))
    {
        uVar4 = IspLogGetEn();
        if (uVar4 & 0x2)
        {
            CamOsPrintf("[%s] Can\'t support HDR mode, eMode = %d\n","CameraIsp_CheckOpenAttrParamValid", pOpenAttr->eMode);
        }
        iVar5 = -1;
    }
    if ((pOpenAttr->eHdrType == eCameraHDRType_EMB) && (uVar2 = IspMid_IsEnableHdrPipe(pOpenAttr->eMode), uVar2 != 0))
    {
        uVar4 = IspLogGetEn();
        if (uVar4 & 0x2)
        {
            CamOsPrintf("[%s] HDR embedded type must be run non-HDR mode only. eHdrType = %d, eMode = %d\n" ,"CameraIsp_CheckOpenAttrParamValid",pOpenAttr->eHdrType,pOpenAttr->eMode);
        }
        iVar5 = -1;
    }
    return iVar5;
}

void CameraIspFPGA_LoadRegister(CameraOpenAttr_t *pOpenAttr)
{
}

int MhalCameraOpen(CameraOpenAttr_t *pOpenAttr)
{
    int nRet = 0;
    IspInOutAttr_t tIspAttr;
    IspMidChData_t *pChData;
    unsigned int nVifCh;
    unsigned int nPreChDataOpenedCounter;
    SensorShutterInfo_t tSnrShutterInfo = {0, 333333333, 30556, 30556};
    u32 u32SnrGainMinInfo = 0;
    u32 u32SnrFps = 30;
    u32 u32SnrGainMaxInfo = 0;
    u32 u32IspGainMax;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if (!pOpenAttr)
    {
        nRet = -1;
        goto MhalCameraOpen_Unlock;
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    CameraChangeMhalCmdqIF(NULL, 0);
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if (CameraIsp_CheckChipCapability(pOpenAttr) != 1)
    {
        ISPMID_ERR("[%s] !!! ISP line buffer can only support up to 3072!!! (W,H) = (%d, %d)\n", __FUNCTION__, pOpenAttr->nCropWidth, pOpenAttr->nCropHeight);
        nRet = -1;
        goto MhalCameraOpen_Unlock;
    }

    if (!hIsp)
    {
        nRet = -1;
        goto MhalCameraOpen_Unlock;
    }

    if (CameraIsp_CheckOpenAttrParamValid(pOpenAttr))
    {
        nRet = -1;
        goto MhalCameraOpen_Unlock;
    }

    nPreChDataOpenedCounter = CameraIsp_ChDataOpenedCounter();

    pChData = g_tIspMidHandler.pChData[pOpenAttr->nSerialCh];
    if (pChData)
    {
        if (pChData->nSensorID != pOpenAttr->nSensorID)
        {
            ISPMID_DBG(KERN_ERR "incompatible ID ch:%u snr:%u neq snr:%u\n", pOpenAttr->nSerialCh, pOpenAttr->nSensorID, pChData->nSensorID);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }
    }
    else
    {
        pChData = (IspMidChData_t *)CamOsMemAlloc(sizeof(IspMidChData_t));
        if (!pChData)
        {
            ISPMID_DBG(KERN_ERR "MhalCameraOpen allocate ISP channel data failed\n");
            nRet = -1;
            goto MhalCameraOpen_Unlock;
        }

        memset(pChData, 0, sizeof(IspMidChData_t));

        pChData->nSensorID = pOpenAttr->nSensorID;

        g_tIspMidHandler.pChData[pOpenAttr->nSerialCh] = pChData;
        ISPMID_INFO("ChData Size = %d", sizeof(IspMidChData_t));
    }

    pChData->bHdrDivModeEn = pOpenAttr->bHdrDivModeEn;
    pChData->eHdrDivFrameType = pOpenAttr->eHdrDivFrameType;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData);

    if (DrvSensorExist(pChData->nSensorID) == 0)
    {
        if (DrvSensorGetPlaneInfoByChn(nVifCh, &pChData->tSrInfo)
            || DrvSensorGetShutterInfo(nVifCh, &tSnrShutterInfo)
            || DrvSensorGetAEMinMaxGain(nVifCh, &u32SnrGainMinInfo, &u32SnrGainMaxInfo)
            || DrvSensorGetFPS(pOpenAttr->nSensorID, &u32SnrFps))
        {
            ISPMID_DBG("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
            ISPMID_DBG("[%s] line:%d DrvSensorGetXXX error! nSensorID = %d(%d), nVifCh = %d\n", __FUNCTION__, 11036, pChData->nSensorID, pOpenAttr->nSensorID, nVifCh);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }
    }
    else
    {
        memset(&pChData->tSrInfo, 0, sizeof(pChData->tSrInfo));
    }

    if (g_nIspSkipFuncFlag & 0x4)
    {
        pOpenAttr->u8ForceIspSclAckEnable = 1;
    }

    ISPMID_DBG("\n===== [%s] begin ===== VifMask : %x\n", __FUNCTION__, DrvIsp_Vif_GetInputMask(hIsp));
    ISPMID_DBG("Ch= %d, SNR ID: 0x%x, VifCh = 0x%x, PreOpen = %d\n", pOpenAttr->nSerialCh, pOpenAttr->nSensorID, nVifCh, nPreChDataOpenedCounter);
    ISPMID_DBG("3DNR = %d, Rotation = %d, AckTie : %d\n", pOpenAttr->n3DNRLevel, pOpenAttr->eRotationType, pOpenAttr->u8ForceIspSclAckEnable);
    ISPMID_DBG("(W, H): (%d, %d)\n", pOpenAttr->nCropWidth, pOpenAttr->nCropHeight);
    ISPMID_DBG("PixelFmt: %d, BayerID: %d, YuvOrder: %d\n", pOpenAttr->ePixelFmt, pOpenAttr->eBayerID, pOpenAttr->eYuvOrder);
    ISPMID_DBG("Mode: %d, HdrType: %d\n", pOpenAttr->eMode, pOpenAttr->eHdrType);
    ISPMID_DBG("GroupID: %d, Sync3A Type: %d\n", pOpenAttr->eChGroupID, pOpenAttr->eChSync3AType);
    ISPMID_DBG("HDR Div En: %d, Hdr type: %d\n", pOpenAttr->bHdrDivModeEn, pOpenAttr->eHdrDivFrameType);

    if (pChData->bChEnabled)
    {
        ISPMID_DBG("=== Reopen ch[%d] ===\n", pOpenAttr->nSerialCh);
        if (CameraIsp_VifCh2IspPipe(nVifCh, pChData) == 0)
        {
            CameraIsp_UnRegisterCallbackAPI(pChData);
            if (!IspMid_IsFrameMode(pChData->eRunningMode))
            {
                CameraIspCmdqBuffer_CleanCmdq();
                CameraIspCmdqBuffer_DeInit(pChData);
                CameraIsp_HdrPipeDeInit(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);
            }
            CameraIsp_WorkQueueFlush(pChData, (nPreChDataOpenedCounter == 1) ? 0 : 0xFF, 1);
        }
    }
    else
    {
        if (CameraIsp_WorkQueueInit(pChData, nPreChDataOpenedCounter))
        {
            ISPMID_ERR("%s, line:%d CameraIsp_WorkQueueInit error!\n", __FUNCTION__, 11117);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (pOpenAttr->ptMemAlloc)
            g_tIspMidHandler.tMemAlloc = *pOpenAttr->ptMemAlloc;

        DrvIsp_SetDebugFenceID(hIsp, 7, DrvIsp_GetDebugFenceID(hIsp, 7) | (1 << pOpenAttr->nSerialCh));
    }

    CameraIsp_EnableIspRegShadow(pOpenAttr->eMode, 0, 0);

    if (IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
    {
        pOpenAttr->n3DNRLevel = 0;
        CameraIsp_InitChannelFmt(pOpenAttr, pChData);
        CameraIsp_InitIspAttribute(pOpenAttr, pChData, &tIspAttr);

        if (CameraIsp_VifCh2IspPipe(nVifCh, pChData) == 0)
        {
            DrvIsp_SetDebugFenceID(hIsp, 6, IspMid_IsFrameMode(pOpenAttr->eMode));
            CameraIsp_RegisterCallbackAPI(pChData);
        }

        if (nPreChDataOpenedCounter == 0)
            DrvIsp_PowerOn(hIsp, IspMid_IsFrameMode(pChData->eRunningMode));

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            DrvIsp_ApplyIspBypassMode(hIsp);
            DrvIsp_InOutModeConfig(hIsp, &pChData->tIspAttr);
            CameraIsp_HdrPipeInit(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pOpenAttr, pChData, &pChData->tIspAttr);
        }

        ISPMID_INFO("nFlagCus3A = 0x%x\n", g_tIspMidHandler.nFlagCus3A[pOpenAttr->nSerialCh]);
        pChData->nFlagCus3A = 0;
        g_tIspMidHandler.nCurSerialCh = pOpenAttr->nSerialCh;
        pChData->bChEnabled = 1;
        ISPMID_DBG("[%s] ISP bypass mode\n", __FUNCTION__);
        nRet = 0;
        goto MhalCameraOpen_Exit;
    }

    DrvIsp_SetDebugFenceID(hIsp, 6, IspMid_IsFrameMode(pOpenAttr->eMode));

    if (pChData->bChEnabled)
    {
        if (!IspMid_IsFrameMode(pChData->eRunningMode))
            Camera3DNR_DeInit(pChData);
        Camera3DNR_ReleaseBuffer(pChData);
        CameraIsp_EnableChannel3A(pOpenAttr->nSerialCh, 0);

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            DrvIsp_PowerOff(hIsp, 0);
            CameraIspAlgo_3A_ConfigBackup(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            CameraIspAlgo_3A_StatisticDeInit();
            CameraIspAlgo_WDR_DeInit(pChData);
            DrvIsp_ExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 1);
            CameraIspAlgo_WDR_ReleaseBuffer(pChData);
            CameraIsp_HdrPipeReleaseBuffer(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);
        }
        else
        {
            pChData->nCntDrop3A = 1;
            ISPMID_INFO("[%d] Set 3A drop count = %d\n", pOpenAttr->nSerialCh, pChData->nCntDrop3A);
        }

        CameraIspAlgo_DoHdrLinearAeConversion(nVifCh, pOpenAttr->eMode, pChData, &tSnrShutterInfo, u32SnrGainMinInfo, u32SnrGainMaxInfo);
        AeInitParamConversion(pChData->tAe.hAe, &pChData->tAe.tAeInitParam);
        DrvAlgo_IF_IQ_ForceTrigIQ(pChData->tIq[pChData->ntIq_active_index].hIq, IQ_PA_ALL, 0);
    }

    CameraIsp_InitChannelFmt(pOpenAttr, pChData);
    CameraIsp_InitIspAttribute(pOpenAttr, pChData, &tIspAttr);
    CameraIsp_EnableChannel3A(pOpenAttr->nSerialCh, g_tIspMidHandler.nFlagCus3A[pOpenAttr->nSerialCh]);

    ISPMID_INFO("ShutDelay= %d, GainDelay= %d\n", pChData->tSrInfo.nAEShutterDelay, pChData->tSrInfo.nAEGainDelay);
    ISPMID_INFO("nFlagCus3A = 0x%x\n", pChData->nFlagCus3A);
    ISPMID_INFO("nCtrlFlag = 0x%x\n", pChData->nCtrlFlag);

    if (!pChData->bChEnabled)
    {
        CameraIsp_Sync3AInit(pOpenAttr->nSerialCh, pOpenAttr, pChData);

        if (CameraIsp_StatisticsAllocateBuffer(pOpenAttr, pChData))
        {
            ISPMID_DBG("%s, line:%d CameraIsp_StatisticsAllocateBuffer error!\n", __FUNCTION__, 11263);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (CameraMload_Init(pOpenAttr, pChData))
        {
            ISPMID_DBG("%s, line:%d CameraMload_Init error!\n", __FUNCTION__, 11271);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (CameraIspAlgo_LoadIQFile(IspMid_IsHdrDivideMode(pChData) ? pOpenAttr->nSerialCh : ((pChData->nSensorID < 4) ? pChData->nSensorID : 0), &pChData->sIspCfgDbgHnd))
        {
            pChData->nCtrlFlag = 0;

            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.r_gain = 1024;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.gr_gain = 1024;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.gb_gain = 1024;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.b_gain = 1024;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_p0 = 1024;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_p1 = 1024;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_post = 1024;

            pChData->tAe.tAeOutput.Shutter = 5000;
            pChData->tAe.tAeOutput.SensorGain = 3072;
            pChData->tAe.tAeOutput.IspGain = 1024;
            pChData->tAe.tAeOutput.SensorGainHDR = 3072;
            pChData->tAe.tAeOutput.ShutterHDR = 500;
            pChData->tAe.tAeOutput.IspGainHDR = 1024;

            pChData->tAwb.tAwbOutput.tGain.nRgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nGrgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nGbgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nBgain = 1024;

            ISPMID_ERR("\nCameraIspAlgo_LoadIQFile FAIL !!!!!! Line: %d", 11316);
        }
        else
        {
            IspSensorEarlyInitParam_t *pstEarlyInitParam = &pOpenAttr->tIspSnrEarlyInitParam;
            u16 u16AwbRGain = 1024, u16AwbGGain = 1024, u16AwbBGain = 1024;

            if (pstEarlyInitParam->u32Size)
            {
                if (pstEarlyInitParam->u32Revision == 0)
                {
                    u16AwbRGain = pstEarlyInitParam->u.tMasSnrEarlyInitParam.u16SnrEarlyAwbRGain;
                    u16AwbGGain = pstEarlyInitParam->u.tMasSnrEarlyInitParam.u16SnrEarlyAwbGGain;
                    u16AwbBGain = pstEarlyInitParam->u.tMasSnrEarlyInitParam.u16SnrEarlyAwbBGain;
                }
                else if (pstEarlyInitParam->u32Revision == 1)
                {
                    u16AwbRGain = pstEarlyInitParam->u.tCusSnrEarlyInitParam.u16SnrEarlyAwbRGain;
                    u16AwbGGain = pstEarlyInitParam->u.tCusSnrEarlyInitParam.u16SnrEarlyAwbGGain;
                    u16AwbBGain = pstEarlyInitParam->u.tCusSnrEarlyInitParam.u16SnrEarlyAwbBGain;
                }
            }

            u32IspGainMax = IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId) ? 0x3FFF : 0x3FFFF;

            CameraIspAlgo_3A_IQ_Init(pChData, pOpenAttr->nSerialCh, &tSnrShutterInfo, u32SnrGainMinInfo, u32SnrGainMaxInfo, u32IspGainMax, u32SnrFps, tIspAttr.u16IQWidth, tIspAttr.u16IQHeight, u16AwbRGain, u16AwbGGain, u16AwbBGain);

            IspmidAlgoEvent(pOpenAttr->nSerialCh, E_ALGO_TYPE_AE, 1);
            IspmidAlgoEvent(pOpenAttr->nSerialCh, E_ALGO_TYPE_AWB, 1);
            IspmidAlgoEvent(pOpenAttr->nSerialCh, E_ALGO_TYPE_AF, 1);
        }
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode) || ((IspMid_IsFrameMode(pChData->eRunningMode) == 1) && !pChData->bChEnabled))
    {
        if (CameraIspAlgo_WDR_AllocateBuffer(pOpenAttr, pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight))
        {
            ISPMID_DBG("%s, line:%d CameraIspAlgo_WDR_AllocateBuffer error!\n", __FUNCTION__, 11395);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode) || nPreChDataOpenedCounter == 0)
        CameraIspAlgo_WDR_Init(pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);

    if (Camera3DNR_AllocateBuffer(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pOpenAttr->ptMemAlloc, pChData->n3DnrLevel))
    {
        ISPMID_ERR("[%s] line: %d Camera3DNR_AllocateBuffer Error!!!!!\n", __FUNCTION__, 11411);
        nRet = -1;
        goto MhalCameraOpen_Exit;
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        CameraIspAlgo_3A_ConfigCheck(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
        CameraIspAlgo_3A_IQ_Config(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
        CameraIspAlgo_3A_ConfigRestore(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
        DrvIsp_ConfigIspPipeSrcMux(hIsp);
        DrvIsp_InOutModeConfig(hIsp, &pChData->tIspAttr);

        if (CameraIsp_HdrPipeAllocateBuffer(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pOpenAttr, pChData, &pChData->tIspAttr))
        {
            ISPMID_ERR("[%s] line: %d CameraIsp_HdrPipeAllocateBuffer Error!!!!!\n", __FUNCTION__, 11436);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }
        CameraIsp_HdrPipeInit(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pOpenAttr, pChData, &pChData->tIspAttr);
    }

    CameraIsp_RegisterCallbackAPI(pChData);

    if (!IspMid_IsFrameMode(pChData->eRunningMode) || nPreChDataOpenedCounter == 0)
        DrvIsp_PowerOn(hIsp, IspMid_IsFrameMode(pChData->eRunningMode));

    g_tIspMidHandler.nCurSerialCh = pOpenAttr->nSerialCh;
    pChData->bChEnabled = 1;

    CameraIspAlgo_DoIq(pChData, NULL);
    memcpy(&pChData->tIqShdPerFrame[pChData->ntIqPerFrame_active_index], &pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.ShdPerFrame, sizeof(HalIspRegShadowPerFrame_t));
    CameraIspAlgo_RefreshIqGainData(pChData);

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        _CameraIsp_ApplyIQ(&g_tIspMidHandler, pOpenAttr->nSerialCh, eCameraIqGroup0_FS, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
        _CameraIsp_ApplyIQ(&g_tIspMidHandler, pOpenAttr->nSerialCh, eCameraIqGroup0_FE, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
        DrvIsp_ClrCmdqIrq(hIsp, 0x40);

        CameraIsp_AddDGainWorkQueue(pOpenAttr->nSerialCh, pChData, 0, 0);
        IspMidWorkExecute(&pChData->tIspMidWorkQ, 0, ISPMID_WORK_PARAM_TYPE_3A, 1);
    }

    if ((pChData->nCtrlFlag & 0x10) && (!(pChData->nFlagCus3A & 0x2) || pOpenAttr->tIspSnrEarlyInitParam.u32Size))
    {
        CameraIsp_AddSensorShutterGainWorkQueue(nVifCh, pChData, 0, 0, 0);
        IspMidWorkExecute(&pChData->tIspMidWorkQ, 0, ISPMID_WORK_PARAM_TYPE_SENSOR, 1);
    }

    if (IspMid_IsFrameMode(pChData->eRunningMode) == 1)
    {
        CameraIsp_AddIqShadowWorkQueue(pOpenAttr->nSerialCh, pChData, 1, 0, eCameraIqGroup0_FS);
        CameraIsp_AddIqShadowWorkQueue(pOpenAttr->nSerialCh, pChData, 1, 0, eCameraIqGroup0_FE);
        CameraIsp_AddDGainWorkQueue(pOpenAttr->nSerialCh, pChData, 1, 0);
    }

    if (nPreChDataOpenedCounter == 0 || !IspMid_IsFrameMode(pChData->eRunningMode))
    {
        Camera3DNR_Enable(0);
        Camera3DNR_SoftwareResetFor1stFrame(0);
        Camera3DNR_Init(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pChData->n3DnrLevel);
        Camera3DNR_SoftwareResetFor1stFrame(pChData->n3DnrLevel);
        Camera3DNR_Enable(pChData->n3DnrLevel);
    }

MhalCameraOpen_Exit:
    if (!IspMid_IsFrameMode(pChData->eRunningMode))
        CameraIsp_EnableIspRegShadow(pOpenAttr->eMode, 0, 1);

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
        CameraIsp_MaskIspInput(pChData->eRunningMode, CameraIsp_VifCh2IspPipe(nVifCh, pChData), 0);

    if (nRet == -1)
    {
        CameraIsp_HdrPipeReleaseBuffer(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);
        Camera3DNR_ReleaseBuffer(pChData);
        CameraIspAlgo_WDR_ReleaseBuffer(pChData);
        CameraMload_DeInit(pChData);
        CameraIsp_StatisticsReleaseBuffer(pChData);
        CameraIsp_WorkQueueDeInit(pChData, nPreChDataOpenedCounter);
        CamOsMemRelease(pChData);
        g_tIspMidHandler.pChData[pOpenAttr->nSerialCh] = NULL;
    }
    else if (CameraIsp_VifCh2IspPipe(nVifCh, pChData) == 0)
    {
        CameraIspCmdqBuffer_Init(pOpenAttr, pChData);
    }

MhalCameraOpen_Unlock:
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return nRet;
}

void MhalCameraClose(u32 nSerialCh)
{
    u8 uVar1;
    u16 uVar2;
    ISP_DRV_HANDLE handle;
    u32 uVar3;
    u32 uVar4;
    u32 nSensorId;
    IspMidChData_t *pChData_02;
    CameraMode_e eMode;

    handle = DrvIsp_GetHandle();
    uVar3 = IspLogGetEn();
    if (uVar3 & 0x1)
    {
        uVar3 = DrvIsp_Vif_GetInputMask(handle);
        CamOsPrintf("\n===== %s begin, ch = %d, VifMask: 0x%x ===== \n","MhalCameraClose",nSerialCh, uVar3);
    }
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    pChData_02 = g_tIspMidHandler.pChData[nSerialCh];
    if (pChData_02 == NULL)
    {
        uVar3 = IspLogGetEn();
        if (uVar3 & 0x2)
        {
            CamOsPrintf("%s channel %u already closed\n","MhalCameraClose",nSerialCh);
        }
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return;
    }
    if (pChData_02->bChEnabled == 0) goto LAB_00044cf8;
    IspmidAlgoEvent(nSerialCh,E_ALGO_TYPE_AE,0);
    IspmidAlgoEvent(nSerialCh,E_ALGO_TYPE_AWB,0);
    IspmidAlgoEvent(nSerialCh,E_ALGO_TYPE_AF,0);
    CameraIsp_EnableChannel3A(nSerialCh,0);
    pChData_02->bChEnabled = 0;
    uVar3 = CameraIsp_ChDataOpenedCounter();
    uVar1 = IspMid_IsFrameMode(pChData_02->eRunningMode);
    if ((uVar1 == 0) || (uVar3 == 0))
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        CameraChangeMhalCmdqIF(NULL,0);
        CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    }
    uVar2 = DrvIsp_GetDebugFenceID(handle,7);
    DrvIsp_SetDebugFenceID(handle,7,uVar2 & ~(u16)(1 << (nSerialCh & 0xff)));
    if (uVar3 == 0)
    {
        CameraIsp_UnRegisterCallbackAPI(pChData_02);
    }
    CameraIsp_GetVifChBySensorId(pChData_02);
    eMode = pChData_02->eRunningMode;
    uVar1 = IspMid_IsFrameMode(eMode);
    if (uVar1 == 0)
    {
        uVar4 = CameraIsp_VifCh2IspPipe((u32)pChData_02,pChData_02);
        CameraIsp_MaskIspInput(eMode,uVar4,1);
        if (uVar3 == 0)
        {
            uVar1 = IspMid_IsFrameMode(pChData_02->eRunningMode);
            if (uVar1 == 0)
            {
                CameraIspCmdqBuffer_CleanCmdq();
            }
LAB_00044cd4:
            CameraIspCmdqBuffer_DeInit(pChData_02);
        }
    }
    else if (uVar3 == 0) goto LAB_00044cd4;
    uVar1 = IspMid_IsYUV(eCameraPixelFormat_Invalid,pChData_02);
    if (uVar1 == 0)
    {
        CameraIsp_WorkQueueFlush(pChData_02,uVar3,0);
        CameraIsp_WorkQueueDeInit(pChData_02,uVar3);
        if (uVar3 == 0)
        {
            uVar4 = CameraIsp_VifCh2IspPipe((u32)pChData_02,pChData_02);
            CameraIsp_HdrPipeDeInit(uVar4,pChData_02);
        }
        CameraIsp_EnableIspRegShadow(pChData_02->eRunningMode,0,0);
        if (uVar3 == 0)
        {
            uVar1 = IspMid_IsFrameMode(pChData_02->eRunningMode);
            DrvIsp_PowerOff(handle,uVar1);
            Camera3DNR_DeInit(pChData_02);
            CameraIspAlgo_3A_StatisticDeInit();
            CameraIspAlgo_WDR_DeInit(pChData_02);
            DrvIsp_ExtWdmaActDisable(handle,ISP_WDMA_ISP_OUT,1);
        }
        CameraIspAlgo_WDR_ReleaseBuffer(pChData_02);
        uVar3 = CameraIsp_VifCh2IspPipe((u32)pChData_02,pChData_02);
        CameraIsp_HdrPipeReleaseBuffer(uVar3,pChData_02);
        Camera3DNR_ReleaseBuffer(pChData_02);
        CameraIspAlgo_3A_IQ_DeInit(pChData_02);
        CameraIsp_Sync3ADeinit(nSerialCh,pChData_02);
        nSensorId = pChData_02->nSensorID;
        if (3 < nSensorId)
        {
            nSensorId = 0;
        }
        CameraIspAlgo_UnloadIQFile(nSensorId,&pChData_02->sIspCfgDbgHnd);
        pChData_02->sIspCfgDbgHnd = (ISP_DBGBUF_HANDLE)0x0;
        CameraMload_DeInit(pChData_02);
        CameraIsp_StatisticsReleaseBuffer(pChData_02);
    }
    else if (uVar3 == 0)
    {
        uVar1 = IspMid_IsFrameMode(pChData_02->eRunningMode);
        DrvIsp_PowerOff(handle,uVar1);
    }
LAB_00044cf8:
    memset(pChData_02,0,0x186b0);
    g_tIspMidHandler.pChData[nSerialCh] = NULL;
    CamOsMemRelease(pChData_02);
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    uVar3 = IspLogGetEn();
    if (!(uVar3 & 0x1))
    {
        return;
    }
    CamOsPrintf("===== %s, %d end. ===== \n","MhalCameraClose",0x2dc3);
}

int CameraOpen(CameraMode_e eMode)
{
    CameraOpenAttr_t tAttr;

    memset(&tAttr, 0, sizeof(CameraOpenAttr_t));
    tAttr.ePixelFmt = eCameraPixelFormat_Invalid;
    tAttr.eBayerID = eCamerBayerID_Invalid;
    tAttr.eMode = eMode;

    return MhalCameraOpen(&tAttr);
}

void CameraClose(void)
{
    MhalCameraClose(0);
}

int CameraInit(void)
{
    int sRet;

    CameraIsp_Resume();
    sRet = CameraCmdqGetCmdqService();

    return sRet;
}

void CameraDeInit(void)
{
    CameraCmdqReleaseCmdqService();
    CameraIsp_Suspend();
}
