#include "../../../common/mhal_common.h"
#include "../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/hal/infinity6c/inc/camalgo/iq_apiset.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../../ispalgo/hal/infinity6c/pub/mi_isp_iq_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../mload/drv/inc/mload_common.h"
#include "../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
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
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../inc/isp_utility.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/libcamera_private.h"
#include "../../../ispscl/ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"
#include "../../inc/isp_cus3a_sync.h"
#include "../../../vif/drv/inc/drv_vif.h"

typedef enum
{
    eCameraIqGroup0_FS = 1,
    eCameraIqGroup0_FE = 2,
    eCameraIqSegment1 = 16,
    eCameraIqSegment2 = 32,
    eCameraIqSegment3 = 64,
    eCameraIqSegment4 = 128,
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
    MS_BOOL bAfBackup;
    u8 u8AfSource;
    IspAfWin_t tAfWin;
    IspAfFilterAttr_t tAfFilterAttr;
    IspAfFilterSq_t tAfFilterSq;
    IspAfYParam_t tAfYParam;
    IspAfYMap_t tAfYMap;
    IspAfLdg_t tAfLdg;
    IspAfBnr_t tAfBNR;
    IspAfPreFilter_t tAfPreFilter;
    IspAfFirFilter_t tAfFirFilter;
    IspAfPeakMode_t tAfPeakMode;
    IspAfGMode_t tAfGMode;
} IspInOutAttrBackup_t;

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

inline u8 IspmidLogFlagEnabled(u32 u32CheckFlagBit);
int _CameraIspBindVifWdma2IspDevice(u32 nWdmaId, u32 nIspDevId);
inline int _CameraIspUnbindVifWdma2IspDevice(u32 nWdmaId);
int _CameraIspGetIspDeviceMapByWdmaId(u32 nWdmaId, u32 *pu32IspDevId);
static inline void _IspMid_ReadChipInfo(void);
inline void CameraIspSetCus3ABypass(u32 nDevId, u32 nCh, int mode, int bypass);
inline u32 CameraIspGetCus3ABypass(u32 nDevId, u32 nCh);
void CameraIspSetHdrRingDivider(u32 nDevId, u32 nDiv);
inline u32 CameraIspGetHdrRingDivider(u32 nDevId);
void CameraIspSetRotParam(u32 nDevId, u32 u32SliceRatio, MS_BOOL bExtraEn, u32 u32ClockRatioBeta);
u64 CameraGetCurTime(CamOsTimeDiffUnit_e eUnit);
int CameraTimeDiff(CameraTimeInfo_t *ptStart, CameraTimeInfo_t *ptEnd, CamOsTimeDiffUnit_e eUnit);
inline int CameraIspCheckVifMaskReady(u32 nDevId, CameraMode_e eRunningMode, u32 nCh, u32 nMask);
int CameraIsp_MaskVifInput(u32 nDevId, CameraMode_e eRunningMode, u32 nCh, u32 nMaskEn);
u8 CameraIsp_MaskIspInput(u32 nDevId, CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn);
u32 CameraIsp_EnableIspRegShadow(u32 nDevId, CameraMode_e eRunningMode, u32 nPipe, u8 u8En);
void IspMidRegWM(MHAL_CMDQ_CmdqInterface_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uVal, u16 Mask);
u16 IspReadRegWithBankAddr(u32 u32BankAddr);
static inline u8 _IspMid_ReadDramId(void);
static inline u16 _IspMid_ReadResolutionId(void);
static inline MS_BOOL CameraIsp_CheckChipCapability(CameraOpenAttr_t *pAttr);
static inline u16 _IspMid_GetVpeCmdqFenceId(void);
int CameraIsp_RegisterCallbackAPI(IspMidChData_t *pChData);
inline int CameraIsp_UnRegisterCallbackAPI(IspMidChData_t *pChData);
CameraCtrlMode_e IspMid_GetCtrlMode(CameraMode_e eMode);
inline u8 IspMid_IsDspMode(CameraMode_e eMode);
u8 IspMid_IsEnableHdrPipe(CameraMode_e eMode);
inline u8 IspMid_IsHdrType(CameraHDRType_e eHdrType);
inline u8 IspMid_IsHdrDcgType(CameraHDRType_e eHdrType);
u8 IspMid_IsRGBIRType(SEN_RGBIR eRGBIRID);
u8 IspMid_IsPreRotMode(IspRotationType_e eRotType);
inline u8 IspMid_IsPost3DNR(CameraMode_e eMode, CameraHDRType_e eHdrType);
inline u8 IspMid_IsYUV(CameraPixelFormat_e ePixelFmt, IspMidChData_t *pChData);
inline u8 IspMid_IsGamma16to12Enable(CameraMode_e eMode, CameraHDRType_e eHdrType, CameraPixelFormat_e ePixelFmt);
inline u8 IspMid_IsSensorBindExist(u32 nSensorID);
inline u8 IspMid_IsSegPipeExist(CameraIspSegPos_e eSegPipe, u32 nDspStartSeg, u32 nDspEndSeg);
inline u8 IspMid_IsBypassSensorSetting(u32 nDevId, u32 nCh, IspMidChData_t *pChData);
inline void CameraSwitchToNextIqIndex(IspMidChData_t *pChData);
void CameraSwitchToNextIqPerFrameIndex(IspMidChData_t *pChData);
void _IspIqApplyShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char nLoadAllMode, HalIspRegShadowPerFrame_t *pShdPerFrame);
void _CameraIsp_ApplyIQ(IspMidHandle_t *pIspMidHandler, u32 nChIndex, u32 nIqGroup, u32 utIq_index, u32 utIqPerFrame_index);
void Camera3DNR_GetConfigByLevel(u32 n3DnrLevel, u32 *pnDnrEngineToEnableNum, Isp3DNRCompressLevel_e *ptDnrEngineCompressLevel);
void Camera3DNR_SoftwareResetFor1stFrame(u32 nDevId, u32 u323dnr_level);
void Camera3DNR_SoftwareResetAfter1stFrame(u32 nDevId, u32 u323dnr_level, u32 u32FrameCount, IspInOutAttr_t *ptIspAttr);
void Camera3DNR_Enable(u32 nDevId, u32 n3DnrLevel, u8 b3DnrBypassEn);
inline u8 Camera3DNR_BlockWidth(u8 u8DramID, IspDNRDramRowMode_e RowMode, Isp3DNRCompressLevel_e eCompressLevel, u32 width);
int Camera3DNR_AllocateBuffer(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, CameraMemAlloctor_t *ptMemAlloc, u32 n3DnrLevel);
int Camera3DNR_ReleaseBuffer(IspMidChData_t *pChData, MS_BOOL bIs3Dnr, MS_BOOL bIsRot);
void Camera3DNR_Init(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, u32 n3DnrLevel);
void Camera3DNR_DeInit(IspMidChData_t *pChData);
int CameraIsp_StatisticsAllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_StatisticsReleaseBuffer(IspMidChData_t *pChData);
int CameraMload_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraMload_DeInit(IspMidChData_t *pChData);
void CameraIsp_3A_FrameCntInit(IspMidChData_t *pChData, u32 nSerialCh);
inline int CameraIspAlgo_GetAeHdrModeBySensorGainShutter(u32 u32ae_gain_ctl_num, u32 u32ae_shutter_ctl_num, MS_U8 eRunningMode, MS_U8 *pu8hdr_mode);
inline int CameraIspAlgo_DoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param);
int CameraIspAlgo_DoHdrLinearAeConversion(u32 nVifCh, CameraMode_e eMode, IspMidChData_t *pChData, SensorShutterInfo_t *ptSensorShutterInfo, u32 nSnrGainMin, u32 nSnrGainMax);
u32 _IspGetDelayValidStatsFrame(IspMidChData_t *pChData);
void CameraIspAlgo_3A_IQ_Init(IspMidChData_t *pChData, u32 nSerialCh, SensorShutterInfo_t *pShutterInfo, u32 GainMinInfo, u32 GainMaxInfo, u32 IspGainMax, u32 FPSInfo, u16 IQWidth, u16 IQHeight, u16 Rgain, u16 Ggain, u16 Bgain);
inline void CameraIspAlgo_3A_IQ_DeInit(IspMidChData_t *pChData);
inline void CameraIspAlgo_SnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
inline void CameraIspAlgo_RoseSnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
void CameraIspAlgo_IQ_SizeConfig(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_StatisticInit(IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_StatisticDeInit(IspMidChData_t *pChData);
int CameraIspAlgo_WDR_AllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, u32 nWidth, u32 nHeight);
int CameraIspAlgo_WDR_ReleaseBuffer(IspMidChData_t *pChData);
void CameraIspAlgo_WDR_Init(IspMidChData_t *pChData, u32 nWidth, u32 nHeight);
inline void CameraIspAlgo_WDR_DeInit(IspMidChData_t *pChData);
inline void CameraIspAlgo_3A_ConfigBackup(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
inline void CameraIspAlgo_3A_ConfigRestore(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
inline void CameraIspAlgo_3A_ConfigCheck(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
inline void CameraIspAlgo_3A_IQ_Config(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
inline void CameraIspAlgo_3A_IQ_LoadApiBin(u32 nDevId, u32 nSerialCh);
void CameraIspAlgo_DoAe(ISP_DRV_HANDLE isp_drv_handle, IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_DoAwb(IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraISP_SyncIqDirtyShd(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx);
void CameraISP_UpdateIqDirtyShd(IspMidChData_t *pChData);
void CameraISP_UpdateIqShdPerFrame(IspMidChData_t *pChData);
void CameraISP_UpdateIqTableISP(IqInfo_t *pIqDst, IqInfo_t *pIqSrc);
void CameraISP_UpdateIqTableMload(IqInfo_t *pIqDst, IqInfo_t *pIqSrc);
void CameraISP_UpdateIqTable(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx);
void CameraIspAlgo_DoIq(IspMidChData_t *pChData, IspAllStats_t *ptStats, u8 init);
void CameraIspAlgo_DoIqPerFrame(IspMidChData_t *pChData, IspAllStats_t *ptStats);
inline void CameraIspAlgo_RefreshIqGainData(IspMidChData_t *pChData);
void CameraIspAlgo_UpdateIQ(IspMidChData_t *pChData, IspAllStats_t *ptStats, u32 u32FrameNum);
void CameraIsp_SensorShutterGainCompensation(u32 nVifCh, IspMidChData_t *pChData);
void IspMidWqApplyIqShadow(void *pParam, u32 nIqGroup);
IspMidWorkResult_e CameraIsp_AddIqShadowWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, u32 nCameraShadowGroup);
inline int CameraIspApplyLastDgain(u32 nSerialCh, IspMidChData_t *pChData, u32 nIqGroup);
void IspMidWqApplyDGain(void *pParam, u32 nIqGroup);
inline IspMidWorkResult_e CameraIsp_AddDGainWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup);
inline void IspMidApplyDGainMode(ISP_DRV_HANDLE hIsp, u16 nDgainMode, u32 nCameraGainGroup);
inline void IspMidWqSetSensorShutter(void *pParam, u32 nIqGroup);
inline void IspMidWqSetSensorGain(void *pParam, u32 nIqGroup);
IspMidWorkResult_e CameraIsp_AddSensorShutterGainWorkQueue(u32 nIspCh, u32 nVifCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff);
void IspWqIspApplyAeOutputParam(void *pParam, u32 nIqGroup);
inline void CameraISP_AddAeOutputParamWorkQueue(u32 nChSerialNum, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff);
inline void IspMidWqApplyAeFNx10(void *pParam, u32 nIqGroup);
inline IspMidWorkResult_e CameraIsp_AddAeFNx10WorkQueue(u32 nVifCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32AeFNx10_Frm_Cnt_Diff);
inline void CameraIsp_SensorAeNotify(u32 nVifCh, IspMidChData_t *pChData, SensorNotifyType_e eNofityFrameType);
void CameraIspAlgo_AWB_SwitchSourceHdrPipe(u32 nSerialCh, IspMidChData_t *pChData);
void CameraIspAlgo_AWB_SwitchSourceHdrPipeFrameMode(u32 nSerialCh, IspMidChData_t *pChData);
void CameraIspAlgo_Histo_SwitchSourceHdrPipeFrameMode(u32 nSerialCh, IspMidChData_t *pChData);
void SensorFrameDoneProc(void *pData, void *pParam, void *pVifWdmaId);
void SensorFrameDoneISR(void *pData, void *pDevId);
inline u64 CameraIspAlgo_AlignNextSensorFID(IspMidChData_t *pChData, u32 u32NextIqFrmCntDiff);
int CameraIspAlgo_IQProcFrame(u32 nCh, IspMidChData_t *pChData, MS_BOOL bCus3AProcFlag, u8 u8Sync3aMode);
void FrameDoneProcFrameMode(u32 nDevId, IspMidChData_t *pChData, long unsigned int nParam);
int CameraIspAlgo_SetAeParamRealtime(u32 nCh, IspMidChData_t *pChData);
int CameraIspAlgo_IQProcRealtime(u32 nCh, IspMidChData_t *pChData);
void FrameDoneProcRealTimeMultiCamMode(u32 nDevId, IspMidChData_t *pChData, long unsigned int nParam);
void FrameDoneProcRealTimeMode(u32 nDevId, IspMidChData_t *pChData, u32 nSerialCh);
inline u32 CameraGetDevIdByIspMidHandle(IspMidHandle_t *ptIspMidHandler);
void FrameDoneProc(void *pData, void *pParam);
void FrameStartProc(void *pData, void *pParam);
void CameraIsp_UpdateFPS(IspMidChData_t *pChData);
int CameraContextSwitchIspPipeActive(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo);
int CameraContextSwitchIspPipeBypass(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo);
int CameraContextSwitch(u32 nDevId, u32 nSerialCh, u64 nMetaInfo, u16 nDspStartSeg, u16 nDspEndSeg);
static s32 CameraMemAlloc(u32 nDevId, u8 *pu8Name, u32 nSize, u64 *pPtr);
static s32 CameraMemFree(u32 nDevId, u64 u64MiuAddr);
static void *CameraMemMap(u64 u64MiuAddr, u32 u32Size, u8 bCache);
static void CameraMemUnmap(void *pVirtAddr);
static s32 CameraFlushCache(void *pVirtAddr, u32 u32Size);
int CameraAllocDmaBuffer(u32 nDevId, void *ptMemAlloc, char *pName, u32 nReqSize, ss_phys_addr_t *pPhysAddr, void **pVirtAddr, ss_miu_addr_t *pMiuAddr, u8 bCache);
int CameraFreeDmaBuffer(u32 nDevId, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nBufSize);
int CameraIsp_WorkQueueInit(IspMidChData_t *pChData, u32 u32OpenCnt);
int CameraIsp_WorkQueueFlush(IspMidChData_t *pChData, u32 u32OpenCnt, MS_BOOL bReOpenFlag);
int CameraIsp_WorkQueueDeInit(IspMidChData_t *pChData, u32 u32OpenCnt);
int CameraIsp_InitChannelFmt(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_InitIspAttribute(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeAllocateBuffer(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeReleaseBuffer(u32 nPipe, IspMidChData_t *pChData);
int CameraIsp_HdrPipeInit(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeDeInit(u32 nPipe, IspMidChData_t *pChData);
int _CameraIspGetRawFetchPathByNode(CameraRawFetchNode_e eNode, u32 *pnRawFetchCh, EXTRDMA_PATH *peExtRdmaPath);
int CameraIsp_RawFetchConfig(u32 nDevId, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int CameraRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int CameraRawFetchTrigger(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eNode, u16 nDspStartSeg, u16 nDspEndSeg);
int CameraRawFetchWaitDone(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eNode, u16 nDspStartSeg, u16 nDspEndSeg, u16 u16IsMutextLock);
int CameraIsp_RawStoreConfig(u32 nDevId, CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg);
inline void CameraISP_ImageStoreLineCntHitProc(void *pData, void *pParam);
int CameraRawStore(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);
int CameraRawStoreWaitDone(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode);
int CameraIspAlgo_LoadIQFile(u32 nCh, void **hnd);
inline void CameraIspAlgo_UnloadIQFile(u32 nSensorId, void **hnd);
int CameraCapture3AStatistic(u32 nDevId, u32 nCh, u32 u32BufType, void *pVirAddr);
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
int CameraIsp_EnableChannel3A(u32 nDevId, unsigned int nSerialCh, u32 nFlagCus3A);
int CameraIsp_EnableCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn);
inline int CameraIsp_GetStatusCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn);
inline int CameraIspEnableChannelInject3AMode(u32 nDevId, u32 nSerialCh, MS_BOOL bInject3AEn);
int CameraIspEnableInject3AMode(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn);
int CameraIsp_SensorI2cRead(u32 nDevId, unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_SensorI2cWrite(u32 nDevId, unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_GetFrameMetaDataInfo(u32 nDevId, u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
inline int CameraIsp_SaveFrameMetaDataInfoToPool(IspMidChData_t *pChData);
int CameraIsp_SetNextFramePTS(u32 nDevId, u32 nSerialCh, CameraSetFramePts_t *ptSetFramePts);
int CameraIspEnableIrq(u32 nDevId, CameraIrqMode_e eMode, u32 u32Enable);
int CameraIspCheckIrq(u32 nDevId, CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus);
int CameraIsp_GetIrqNum(u32 nDevId, u32 *pIrqNum);
int CameraCheckExtWdma420(void);
int CameraCheckSegExtDma(void);
int CameraIspAssignMetadataBuffer(u32 nDevId, u32 nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer);
int CameraIspConfigAckTie1(u32 nDevId, u32 nSerialCh, u8 bEn);
inline void CameraIsp_TriggerFrameEvent(u32 nDev, u32 nSerialCh, u32 nType);
void CameraIsp_TriggerAlgoEvent(u32 nDev, u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);
void CameraIsp_ReopenEvent(u32 nDev, u32 nSerialCh);
int CameraISP_ImageGetResolution(u32 nDevId, u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth);
int CameraISP_ImageStoreGetCounter(u32 nDevId, u32 u32Channel, u32 *pu32IspImageStoreCounter);
void CameraISP_ImageStoreDoneProc(void *pData, void *pParam);
MS_BOOL CameraIspCheckExtDmaRequestFromTool(u32 nDevId, u32 nCh, ss_miu_addr_t *pAddr);
int CameraISP_ImageStoreEnable(u32 nDevId, u32 u32Channel, u32 u32Enable, ss_miu_addr_t u64PhysicalAddr, u32 u32Width, u32 u32Height, u32 u32Node);
void CameraIsp_CaptureHdrRawRdmaDoneProc(void *pData, void *pParam);
inline void CameraIsp_CaptureHdrRawWdmaDoneProc(void *pData, void *pParam);
int CameraIsp_CaptureHdrPipeRawImage(u32 nDevId, u32 u32nChannel, u32 u32Enable, ss_miu_addr_t u64PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth);
inline void CameraIsp_CaptureRawDmaDoneProc(void *pData, void *pParam);
int CameraIsp_CaptureRawImage(u32 nDevId, u32 u32nChannel, u32 u32Pipe, ss_miu_addr_t u64PhysicalAddress);
inline void CameraCmdqRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
inline void CameraCmdqRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
inline unsigned int CameraCmdqRegWMaskMulti(unsigned int nDevId, struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
inline int CameraCmdqPollWait(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int uMask, unsigned int u32TimeNs);
inline void CameraCmdqCmdDelay(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uTimeNs);
inline void CameraCmdqBufModeRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
inline void CameraCmdqBufModeRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
inline unsigned int CameraCmdqBufModeRegWMaskMulti(unsigned int nDevId, struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
int CameraIspAddCmdqWaitEventCmd(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pCmdqIF, IspCmdqIrqEvent_e eIrqEvent);
void CameraIspChangeCmdqIfCallBack(u32 nDevId, IspCmdqIfCbMode_e eIspCmdqIfCbMode);
MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pNew, u8 bCmdQBufEn);
inline int CameraCmdqGetCmdqService(u32 nDevId);
void CameraCmdqReleaseCmdqService(u32 nDevId);
int CameraIspCmdqBuffer_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIspCmdqBuffer_DeInit(IspMidChData_t *pChData, u32 u32OpenCnt);
int CameraIspCmdqBuffer_GetNextWrBufPtr(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_FinishBufferWrite(IspMidChData_t *pChData);
inline int CameraIspCmdqBuffer_Process(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_CleanCmdq(IspMidChData_t *pChData, u32 u32OpenCnt);
void CameraOS_MutexLock(u32 nDevId);
void CameraOS_MutexUnlock(u32 nDevId);
void IspMidEarlyInit(void);
void CameraFinalRelease(void);
int CameraDebugShowInfo(u32 nDevId, char *sBuf, u32 nMaxLen);
inline void CameraDebugSetSensorFPS(u32 nSnrId, u32 nVifCh, unsigned int nFps);
MLOAD_HANDLE CameraDebugGetMloadHandle(void);
void CameraDebugSetControlFlag(u32 nDevId, int nCh, u32 nItem, unsigned char bEn);
void CameraDebugAE(u32 nDevId, int nCh, int cmd, int val);
void CameraDebugAWB(u32 nDevId, int nCh, int cmd, int val);
void CameraDebugAF(int nCh, int cmd, int val);
void CameraDebugIQ(u32 nDevId, int nCh, int cmd, int val);
void CameraSetChDebugLevel(u32 nDevId, u32 nCh, u32 nLevel, u32 nEn);
int CameraCheckChDbgLv(u32 nDevId, u32 nCh, CameraDbgLv_e eDbgLv);
unsigned int CameraIsp_ChDataOpenedCounter(u32 nDevId);
inline unsigned int CameraIsp_GetVifChBySensorId(unsigned int nSensorId, u32 nWdmaId);
inline unsigned int CameraIsp_GetMappingVifCh(IspMidChData_t *pChData);
inline unsigned int CameraIsp_GetVifHdrChOffset(void);
inline unsigned int CameraIsp_VifCh2IspPipe(IspMidChData_t *pChData);
inline u32 CameraIsp_GetNextAfifoId(ISP_DRV_HANDLE hIsp, u32 nCurChOpenCnt, u32 nPreAfifoId);
u32 CameraIsp_GetIspChByAfifoId(u32 nDevId, u32 *pAfifoId, u32 nCurChOpenCnt);
inline u32 CameraIsp_CleanIspCmdqCtxRingBuf(u32 nDevId, IspMidChData_t *pChData);
int CameraIsp_CheckOpenAttrParamValid(CameraOpenAttr_t *pOpenAttr);
inline void CameraIspFPGA_LoadRegister(CameraOpenAttr_t *pOpenAttr);
int CameraCreateIspInstance(CameraCreate_t *pstCreateCfg);
int MhalCameraOpen(u32 nDevId, CameraOpenAttr_t *pOpenAttr);
int MhalCameraClose(u32 nDevId, u32 nSerialCh);
void _MhalCameraInsideClose(u32 nDevId, u32 nSerialCh);
int CameraOpen(CameraMode_e eMode);
void CameraClose(void);
int CameraInit(u32 nDevId);
void CameraDeInit(u32 nDevId);

#define ISP_LOG_DBG     0x1
#define ISP_LOG_ERR     0x2
#define ISP_LOG_ISR     0x4
#define ISP_LOG_INFO    0x8
#define ISP_LOG_SHADOW  0x10
#define ISP_LOG_TIME    0x40

#define ISPMID_LOG(lv, fmt, ...) do { if (IspLogGetEn() & (lv)) CamOsPrintf(fmt, ##__VA_ARGS__); } while (0)
#define ISPMID_DBG(fmt, ...) ISPMID_LOG(ISP_LOG_DBG, fmt, ##__VA_ARGS__)
#define ISPMID_ERR(fmt, ...) ISPMID_LOG(ISP_LOG_ERR, fmt, ##__VA_ARGS__)
#define ISPMID_ISR(fmt, ...) ISPMID_LOG(ISP_LOG_ISR, fmt, ##__VA_ARGS__)
#define ISPMID_INFO(fmt, ...) ISPMID_LOG(ISP_LOG_INFO, fmt, ##__VA_ARGS__)

#define ISP_DEV_MAX 1
#define ISP_MAX_CHANNEL 8
#define ISP_WDMA_MAX 33

#define ISPMID_CHECK_DEV(nDev, ret) do { if ((nDev) >= ISP_DEV_MAX) { ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDev, ISP_DEV_MAX); return ret; } } while (0)

IspMidHandle_t g_tIspMidHandler[1];
u16 g_Ispmid_globallock_Inited[1];

unsigned int g_nIspSkipFuncFlag;

IspAlgoInputHandle g_IspAlgoInput[1];

static u16 gu16CmdIspIdleFenceId[1];

MS_S32 g_IspLoaclMhalCmdqAvailableID[1] = {-1};

u32 IspGetRiuAddrBase(void);
MS_S32 ms_get_temp(void);
void IspDriverThreadWqFlush(u32 nDevId);
u32 GetMiuSelBoundry(void);
int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize);
int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize);
int IspDriverThreadWqStatusNumWorks(u32 nDevId);
int IspDriverThreadWqStatusWorkCounter(u32 nDevId);
int IspDriverThreadWqStatusFuncCounter(u32 nDevId);
int IspDriverThreadWqStatusTimeoutCounter(u32 nDevId);
s32 DrvVifCheckInputMask(u32 nPhyChn, u32 bMask);
u32 DrvVifChnId2DevId(u32 nChnID);
s32 DrvVifDev2GroupId(u8 u8DevID, u8 *u8GroupID);
s32 DrvVifGroup2DevId(u8 u8GroupID, u8 *u8DevID);
s32 DrvVifSnrPad2GroupId(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID);
s32 DrvVifGetVifChnByPipe(u32 u32VifPipe, u32 *u32VifChn);
u64 DrvVifGetSensorFrmCnt64(u32 u32Pipe);

static IspInOutAttrBackup_t tIspAttr_Backup[8];

u32 g_u32IspmidLogFlag;

inline u8 IspmidLogFlagEnabled(u32 u32CheckFlagBit)
{
    return (g_u32IspmidLogFlag & u32CheckFlagBit) ? 1 : 0;
}

u32 g_u32IspmidBayerId = -1;
u32 g_u32Ispmid1stFrames = -1;

IspMidSysInfo_t g_stIspMidSysInfo;
static u32 g_u32Wdma2IspDevIdMap[ISP_WDMA_MAX][2];
int _CameraIspBindVifWdma2IspDevice(u32 nWdmaId, u32 nIspDevId)
{
    unsigned long nVifDevId, nWdmaPhyId;

    if (nWdmaId >= ISP_WDMA_MAX)
        return -1;

    nVifDevId = nWdmaId / 16;
    nWdmaPhyId = nWdmaId % 16;

    g_u32Wdma2IspDevIdMap[nWdmaId][0] = (nIspDevId < ISP_DEV_MAX) ? (nIspDevId + 1) : 0;
    g_u32Wdma2IspDevIdMap[nWdmaId][1]++;

    ISPMID_INFO(KERN_WARNING "[%s] nWdmaId=%d, nVifDevId=%d, nWdmaPhyId=%d\n", __FUNCTION__, nWdmaId, nVifDevId, nWdmaPhyId);

#define ISPMID_REG_SNR_FRAME_DONE(id) \
    do \
    { \
        if (!g_stIspMidSysInfo.hIsrCB_SnrFrameDone_Hnd[nWdmaId]) \
            g_stIspMidSysInfo.hIsrCB_SnrFrameDone_Hnd[nWdmaId] = ISPSCL_ISRCB_RegisterCallback(nVifDevId, eISRCB_ID_ISPSCL_WDMA##id##_HIT_LINE_CNT, SensorFrameDoneISR, (void *)id, (void *)nVifDevId); \
    } while (0)

    switch (nWdmaPhyId)
    {
    case 0:
    default:
        ISPMID_REG_SNR_FRAME_DONE(0);
        break;
    case 1:
        ISPMID_REG_SNR_FRAME_DONE(1);
        break;
    case 2:
        ISPMID_REG_SNR_FRAME_DONE(2);
        break;
    case 3:
        ISPMID_REG_SNR_FRAME_DONE(3);
        break;
    case 4:
        ISPMID_REG_SNR_FRAME_DONE(4);
        break;
    case 5:
        ISPMID_REG_SNR_FRAME_DONE(5);
        break;
    case 6:
        ISPMID_REG_SNR_FRAME_DONE(6);
        break;
    case 7:
        ISPMID_REG_SNR_FRAME_DONE(7);
        break;
    case 8:
        ISPMID_REG_SNR_FRAME_DONE(8);
        break;
    case 9:
        ISPMID_REG_SNR_FRAME_DONE(9);
        break;
    case 10:
        ISPMID_REG_SNR_FRAME_DONE(10);
        break;
    case 11:
        ISPMID_REG_SNR_FRAME_DONE(11);
        break;
    case 12:
        ISPMID_REG_SNR_FRAME_DONE(12);
        break;
    case 13:
        ISPMID_REG_SNR_FRAME_DONE(13);
        break;
    case 14:
        ISPMID_REG_SNR_FRAME_DONE(14);
        break;
    case 15:
        ISPMID_REG_SNR_FRAME_DONE(15);
        break;
    }

    return 0;
}

inline int _CameraIspUnbindVifWdma2IspDevice(u32 nWdmaId)
{
    if (nWdmaId >= ISP_WDMA_MAX)
        return -1;

    ISPMID_DBG("[%s] Ready to unbind wdma=%d, refer=%d\n", __FUNCTION__, nWdmaId, g_u32Wdma2IspDevIdMap[nWdmaId][1]);

    if (g_u32Wdma2IspDevIdMap[nWdmaId][1])
        g_u32Wdma2IspDevIdMap[nWdmaId][1]--;

    if (!g_u32Wdma2IspDevIdMap[nWdmaId][1])
    {
        g_u32Wdma2IspDevIdMap[nWdmaId][0] = 0;
        ISPMID_INFO(KERN_WARNING "[%s] nWdmaId=%d\n", __FUNCTION__, nWdmaId);

        if (g_stIspMidSysInfo.hIsrCB_SnrFrameDone_Hnd[nWdmaId])
            ISPSCL_ISRCB_UnRegisterCallback(g_stIspMidSysInfo.hIsrCB_SnrFrameDone_Hnd[nWdmaId]);
        g_stIspMidSysInfo.hIsrCB_SnrFrameDone_Hnd[nWdmaId] = NULL;
    }

    return 0;
}

int _CameraIspGetIspDeviceMapByWdmaId(u32 nWdmaId, u32 *pu32IspDevId)
{
    if (nWdmaId >= ISP_WDMA_MAX)
        return -1;

    switch (g_u32Wdma2IspDevIdMap[nWdmaId][0])
    {
    case 1:
        *pu32IspDevId = 0;
        return 0;
    case 2:
        *pu32IspDevId = 1;
        return 0;
    default:
        return -1;
    }
}

static ChipInfo_t g_ChipInfo;
static inline void _IspMid_ReadChipInfo(void)
{
    CamOsDramInfo(&g_ChipInfo.tDramInfo);
    g_ChipInfo.u32ChipId = CamOsChipId();
    g_ChipInfo.u32ChipRevision = CamOsChipRevision();
    g_ChipInfo.u16ResolutionId = _IspMid_ReadResolutionId();
}

static u32 g_Cus3ABypassMode[1][8];
inline void CameraIspSetCus3ABypass(u32 nDevId, u32 nCh, int mode, int bypass)
{
    if (bypass)
        g_Cus3ABypassMode[nDevId][nCh] |= mode;
    else
        g_Cus3ABypassMode[nDevId][nCh] &= ~mode;

    ISPMID_DBG("[%s][%d][%d] g_Cus3ABypassMode = 0x%x\n", __FUNCTION__, nDevId, nCh, g_Cus3ABypassMode[nDevId][nCh]);
}

inline u32 CameraIspGetCus3ABypass(u32 nDevId, u32 nCh)
{
    return g_Cus3ABypassMode[nDevId][nCh];
}

static u32 gnHdrRingDivider[1] = {4};
void CameraIspSetHdrRingDivider(u32 nDevId, u32 nDiv)
{
    if (nDiv)
        gnHdrRingDivider[nDevId] = nDiv;
    ISPMID_DBG("[%s][%d] HDR Ring Divider = %d\n", __FUNCTION__, nDevId, gnHdrRingDivider[nDevId]);
}

inline u32 CameraIspGetHdrRingDivider(u32 nDevId)
{
    return gnHdrRingDivider[nDevId];
}

static u32 gnIspRotSliceRatio = 1200;
static u32 gbIspRotExtraEn = 0xFFFFFFFF;
static u32 gnIspRotClockRatioBeta = 1000;
void CameraIspSetRotParam(u32 nDevId, u32 u32SliceRatio, MS_BOOL bExtraEn, u32 u32ClockRatioBeta)
{
    if ((u32SliceRatio >= 1000) && (u32SliceRatio <= 10000))
        gnIspRotSliceRatio = u32SliceRatio;

    gbIspRotExtraEn = bExtraEn ? 1 : 0;

    if ((u32ClockRatioBeta >= 1000) && (u32ClockRatioBeta <= 10000))
        gnIspRotClockRatioBeta = u32ClockRatioBeta;

    ISPMID_DBG("[%s][%d] SliceRatio=%d, ExtraEn=%d, ClockRatioBeta=%d\n", __FUNCTION__, nDevId, gnIspRotSliceRatio, gbIspRotExtraEn, gnIspRotClockRatioBeta);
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

int CameraTimeDiff(CameraTimeInfo_t *ptStart, CameraTimeInfo_t *ptEnd, CamOsTimeDiffUnit_e eUnit)
{
    if (ptStart && ptEnd)
    {
        ptEnd->nTimeCur = CameraGetCurTime(eUnit);

        if (ptEnd->nTimeCur < ptStart->nTimeCur)
            ptEnd->nTimeDiffCur = (ptEnd->nTimeCur - 1) - ptStart->nTimeCur;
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

inline int CameraIspCheckVifMaskReady(u32 nDevId, CameraMode_e eRunningMode, u32 nCh, u32 nMask)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    u32 nPhyChn;

    if (!hIsp)
        return -1;

    if (IspMid_GetCtrlMode(eRunningMode) == E_CTRL_REALTIME_SINGLE)
    {
        nPhyChn = nDevId * 16 + nCh;
        if (DrvVifCheckInputMask(nPhyChn, nMask))
        {
            ISPMID_ERR("[%s] Check Vif Mask time out, ch = %d, mask = %d\n", __FUNCTION__, nPhyChn, nMask);
            return -1;
        }

        if (IspMid_IsEnableHdrPipe(eRunningMode))
        {
            nPhyChn++;
            if (DrvVifCheckInputMask(nPhyChn, nMask))
            {
                ISPMID_ERR("[%s] Check Vif Mask time out, ch = %d, mask = %d\n", __FUNCTION__, nPhyChn, nMask);
                return -1;
            }
        }
    }

    return 0;
}

int CameraIsp_MaskVifInput(u32 nDevId, CameraMode_e eRunningMode, u32 nCh, u32 nMaskEn)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

    if (!hIsp)
        return -1;

    if (IspMid_GetCtrlMode(eRunningMode) != E_CTRL_REALTIME_SINGLE)
        return 0;

    DrvIspVifSetInputMask(hIsp, nCh, nMaskEn);
    if (IspMid_IsEnableHdrPipe(eRunningMode))
        DrvIspVifSetInputMask(hIsp, nCh + 1, nMaskEn);

    if (CameraIspCheckVifMaskReady(nDevId, eRunningMode, nCh, nMaskEn))
        return -1;

    return 0;
}

u8 CameraIsp_MaskIspInput(u32 nDevId, CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    u8 u8PreMaskEn;

    if (!hIsp)
        return 0;

    if (g_nIspSkipFuncFlag & 0x20000)
        return 0;

    if ((IspMid_GetCtrlMode(eRunningMode) == E_CTRL_REALTIME_SINGLE) && IspMid_IsEnableHdrPipe(eRunningMode))
        DrvIspSetIspInputMask(hIsp, nPipe + 1, u8MaskEn, 1, 0);
    u8PreMaskEn = DrvIspSetIspInputMask(hIsp, nPipe, u8MaskEn, 1, 0);

    return u8PreMaskEn;
}

u32 CameraIsp_EnableIspRegShadow(u32 nDevId, CameraMode_e eRunningMode, u32 nPipe, u8 u8En)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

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
        unsigned long *regAddr = (unsigned long *)(IspGetRiuAddrBase() + (((uBank << 8) + (uOffset << 1)) << 1));
        u16 regVal = *(volatile u16 *)regAddr;

        regVal = (regVal & ~Mask) | (uVal & Mask);
        *(volatile u32 *)regAddr = regVal;
    }
}

u16 IspReadRegWithBankAddr(u32 u32BankAddr)
{
    unsigned long ulCurAddr = IspGetRiuAddrBase() + ((u32BankAddr & 0xFFFFFF) << 1);
    u16 u16Value = *(volatile u16 *)ulCurAddr;

    return u16Value;
}

static inline u8 _IspMid_ReadDramId(void)
{
    return DrvIspReadDramId();
}

static inline u16 _IspMid_ReadResolutionId(void)
{
    return DrvIspReadResolutionId();
}

static inline MS_BOOL CameraIsp_CheckChipCapability(CameraOpenAttr_t *pAttr)
{
    return DrvIspCheckChipCapability(pAttr->nCropWidth, pAttr->nCropHeight);
}

static inline u16 _IspMid_GetVpeCmdqFenceId(void)
{
    return DrvIspGetVpeCmdqFenceId();
}

int CameraIsp_RegisterCallbackAPI(IspMidChData_t *pChData)
{
    u32 nDevId;
    ISP_DRV_HANDLE hIsp;

    if (!pChData)
    {
        ISPMID_DBG("%s channel not exist\n", __FUNCTION__);
        return -1;
    }

    nDevId = pChData->nDevId;
    ISPMID_CHECK_DEV(nDevId, -1);

    hIsp = DrvIspGetHandle(nDevId);

    if (DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_FRAME_DONE, FrameDoneProc, &g_tIspMidHandler[nDevId]))
        return -1;

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) || (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI))
    {
        if (DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_FRAME_START, FrameStartProc, &g_tIspMidHandler[nDevId]))
            return -1;
    }

    return 0;
}

inline int CameraIsp_UnRegisterCallbackAPI(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp;

    if (!pChData)
    {
        ISPMID_DBG("%s channel not exist\n", __FUNCTION__);
        return -1;
    }

    hIsp = DrvIspGetHandle(pChData->nDevId);
    DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_FRAME_START, NULL, NULL);
    DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_FRAME_DONE, NULL, NULL);
    DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, NULL, NULL);

    return 0;
}

CameraCtrlMode_e IspMid_GetCtrlMode(CameraMode_e eMode)
{
    CameraCtrlMode_e eRet;

    switch (eMode)
    {
    case eFrameModeNoHDR:
    case eFrameModeHDR:
    case eFrameModeYUV:
    case eDspModeNoHDR:
    case eDspModeHDR:
        eRet = E_CTRL_FRAME;
        break;
    case eRealTimeMultiCam:
        eRet = E_CTRL_REALTIME_MULTI;
        break;
    default:
        eRet = E_CTRL_REALTIME_SINGLE;
        break;
    }

    return eRet;
}

inline u8 IspMid_IsDspMode(CameraMode_e eMode)
{
    u8 nRet = 0;

    if ((eMode == eDspModeNoHDR) || (eMode == eDspModeHDR))
        nRet = 1;

    return nRet;
}

u8 IspMid_IsEnableHdrPipe(CameraMode_e eMode)
{
    u8 nRet = 0;

    if ((eMode == eRealTimeModeHDR) || (eMode == eFrameModeHDR) || (eMode == eDspModeHDR))
        nRet = 1;

    return nRet;
}

inline u8 IspMid_IsHdrType(CameraHDRType_e eHdrType)
{
    u8 nRet = 0;

    if ((eHdrType == eCameraHDRType_VC) || (eHdrType == eCameraHDRType_DOL) || (eHdrType == eCameraHDRType_EMB) || (eHdrType == eCameraHDRType_LI) || (eHdrType == eCameraHDRType_DCG))
        nRet = 1;

    return nRet;
}

inline u8 IspMid_IsHdrDcgType(CameraHDRType_e eHdrType)
{
    u8 nRet = 0;

    if (eHdrType == eCameraHDRType_DCG)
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

u8 IspMid_IsPreRotMode(IspRotationType_e eRotType)
{
    return DrvIspIsPreRotMode(eRotType) ? 1 : 0;
}

inline u8 IspMid_IsPost3DNR(CameraMode_e eMode, CameraHDRType_e eHdrType)
{
    if (DrvIspIsHwPost3DNR() || IspMid_IsEnableHdrPipe(eMode) || IspMid_IsHdrType(eHdrType))
        return 1;

    return 0;
}

inline u8 IspMid_IsYUV(CameraPixelFormat_e ePixelFmt, IspMidChData_t *pChData)
{
    if ((ePixelFmt == eCameraPixelFormat_YUYV) || (ePixelFmt == eCameraPixelFormat_NV12) || (pChData && (pChData->tIspAttr.bIsDomainYUV || (pChData->eRunningMode == eFrameModeYUV))))
        return 1;

    return 0;
}

inline u8 IspMid_IsGamma16to12Enable(CameraMode_e eMode, CameraHDRType_e eHdrType, CameraPixelFormat_e ePixelFmt)
{
    if (IspMid_IsEnableHdrPipe(eMode) || IspMid_IsHdrType(eHdrType) || (ePixelFmt == eCameraPixelFormat_Bayer16BPP))
        return 1;

    return 0;
}

inline u8 IspMid_IsSensorBindExist(u32 nSensorID)
{
    if ((nSensorID < 3) && (DrvSensorExist(nSensorID) == 0))
        return 1;

    return 0;
}

inline u8 IspMid_IsSegPipeExist(CameraIspSegPos_e eSegPipe, u32 nDspStartSeg, u32 nDspEndSeg)
{
    if ((eSegPipe >= nDspStartSeg) && (eSegPipe <= nDspEndSeg))
        return 1;

    return 0;
}

inline u8 IspMid_IsBypassSensorSetting(u32 nDevId, u32 nCh, IspMidChData_t *pChData)
{
    return pChData->bInject3AEn ? 1 : 0;
}

inline void CameraSwitchToNextIqIndex(IspMidChData_t *pChData)
{
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 1409);
        return;
    }

    pChData->ntIq_active_index = (pChData->ntIq_active_index + 1) % 3;
}

void CameraSwitchToNextIqPerFrameIndex(IspMidChData_t *pChData)
{
    if (!pChData || !pChData->bChEnabled)
        ISPMID_ERR("%s, ch data:%p\n", __FUNCTION__, pChData);

    pChData->ntIqPerFrame_active_index = (pChData->ntIqPerFrame_active_index + 1) % 9;
}

void _IspIqApplyShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char nLoadAllMode, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    unsigned int nIqBlk;
    unsigned int tIqBlk_Group0FE_Table[] = {SHAD_WDRTBL};
    unsigned int nGroup0FE_TableSize = sizeof(tIqBlk_Group0FE_Table) / sizeof(tIqBlk_Group0FE_Table[0]);
    unsigned int nGroup0FE_TableIndex;

    ISPMID_LOG(ISP_LOG_SHADOW, "IspShadow apply\n");

    for (nIqBlk = 0; nIqBlk < E_SHAD_ISP_BLKMAX; nIqBlk++)
    {
        if ((nLoadAllMode & 0x1) || pIspShd->dirty[nIqBlk])
        {
            for (nGroup0FE_TableIndex = 0; nGroup0FE_TableIndex < nGroup0FE_TableSize; nGroup0FE_TableIndex++)
            {
                if (nIqBlk == tIqBlk_Group0FE_Table[nGroup0FE_TableIndex])
                    break;
            }

            if (nGroup0FE_TableIndex < nGroup0FE_TableSize)
            {
                if (eIqGroup == eCameraIqGroup0_FS)
                    continue;
            }
            else
            {
                if (eIqGroup == eCameraIqGroup0_FE)
                    continue;
            }

            DrvIspApplyShadow(handle, &pIspShd->Shd, pShdPerFrame, nIqBlk);
            pIspShd->dirty[nIqBlk] = 0;
            ISPMID_LOG(ISP_LOG_SHADOW, "IspReg apply ID=%d\n", nIqBlk);
        }
    }
}

void _CameraIsp_ApplyIQ(IspMidHandle_t *pIspMidHandler, u32 nChIndex, u32 nIqGroup, u32 utIq_index, u32 utIqPerFrame_index)
{
    IspMidChData_t *pChData = pIspMidHandler->pChData[nChIndex];
    MloadCmdqIf_t *pCmdqIF;
    IqInfo_t *pIq;
    ISP_DRV_HANDLE hIsp;
    unsigned char nLoadAllMode;
    u32 nDevId;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error! nCh %d\n", __FUNCTION__, 1574, nChIndex);
        return;
    }

    nDevId = pChData->nDevId;
    pIq = &pChData->tIq[utIq_index];
    hIsp = DrvIspGetHandle(nDevId);
    if (!hIsp)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 1583);
        return;
    }

    if ((pChData->tIspAttr.eMode == eIspInOutMode_DspModeNoHDR) || (pChData->tIspAttr.eMode == eIspInOutMode_DspModeHDR))
    {
        if (CameraCheckChDbgLv(nDevId, nChIndex, E_CAMERA_DBG_LV_2))
            ISPMID_DBG("[ApplyIQ][%d][%d] IqGroup(0x%x), IQ(%d, %d)\n", nDevId, nChIndex, nIqGroup, utIq_index, utIqPerFrame_index);
    }
    else
    {
        if (CameraCheckChDbgLv(nDevId, nChIndex, E_CAMERA_DBG_LV_2) && (nIqGroup == eCameraIqGroup0_FS))
            ISPMID_DBG("[ApplyIQ][%d][%d] IQ(%d, %d)\n", nDevId, nChIndex, utIq_index, utIqPerFrame_index);
    }

    nLoadAllMode = (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE) ? 1 : 0;

    if (nIqGroup == eCameraIqGroup0_FS)
    {
        pChData->nApplyIQFsResult = 0;
        pChData->u32ApplyIQFsCnt++;
        if ((pChData->nCtrlFlag & 0x3) && (pChData->IqNE0.dummy2 != 0xDB))
            _IspIqApplyShadow(hIsp, &pIq->tIqOutput.tIsp, eCameraIqGroup0_FS, nLoadAllMode, &pChData->tIqShdPerFrame[utIqPerFrame_index]);

        if (g_nIspSkipFuncFlag & 0x100)
            DrvIsp3dnrPvEnable(hIsp);
    }
    else if (nIqGroup & (eCameraIqSegment1 | eCameraIqSegment2 | eCameraIqSegment3 | eCameraIqSegment4))
    {
        pChData->nApplyIQFsResult = 0;
        pChData->u32ApplyIQFsCnt++;
    }

    if (nIqGroup & (eCameraIqGroup0_FS | eCameraIqSegment1 | eCameraIqSegment2 | eCameraIqSegment3 | eCameraIqSegment4))
    {
        if ((pChData->nCtrlFlag & 0xC) && (pChData->IqNE0.dummy2 != 0xDB) && (nIqGroup != eCameraIqSegment1))
        {
            pCmdqIF = (MloadCmdqIf_t *)&pIspMidHandler->tIspCmdQ;
            if (!pIspMidHandler->tIspCmdQ.RegWM)
                pCmdqIF = NULL;

            if (!nLoadAllMode)
                pChData->nMloadFireResult = IspMloadCombieSet(pChData->hMload, &pChData->tIqMloadPerFrame[utIqPerFrame_index], pCmdqIF, 0x1);
            else if ((nIqGroup & eCameraIqGroup0_FS) && (pChData->nMloadFireResult == -1))
                pChData->nMloadFireResult = IspMloadCombieSet(pChData->hMload, &pChData->tIqMloadPerFrame[utIqPerFrame_index], pCmdqIF, 0x81);

            if (pChData->nMloadFireResult == 0)
                pChData->u32MloadProcCnt++;
            else if (nLoadAllMode)
                pChData->u32MloadLostCnt++;
        }
        else
        {
            pChData->nMloadFireResult = -1;
        }
    }
}

void Camera3DNR_GetConfigByLevel(u32 n3DnrLevel, u32 *pnDnrEngineToEnableNum, Isp3DNRCompressLevel_e *ptDnrEngineCompressLevel)
{
    switch (n3DnrLevel)
    {
    case 0:
    default:
        *pnDnrEngineToEnableNum = 0;
        ptDnrEngineCompressLevel[0] = eIsp3DNRCompressLevel_0;
        ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
        break;
    case 1:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineCompressLevel[0] = eIsp3DNRCompressLevel_6;
        ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
        break;
    case 2:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineCompressLevel[0] = eIsp3DNRCompressLevel_5;
        ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
        break;
    case 3:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineCompressLevel[0] = eIsp3DNRCompressLevel_4;
        ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
        break;
    case 4:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineCompressLevel[0] = eIsp3DNRCompressLevel_3;
        ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
        break;
    case 5:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineCompressLevel[0] = eIsp3DNRCompressLevel_2;
        ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
        break;
    case 6:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineCompressLevel[0] = eIsp3DNRCompressLevel_1;
        ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
        break;
    case 7:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineCompressLevel[0] = eIsp3DNRCompressLevel_7;
        ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
        break;
    }

    if (*pnDnrEngineToEnableNum > 1)
        *pnDnrEngineToEnableNum = 1;
}

void Camera3DNR_SoftwareResetFor1stFrame(u32 nDevId, u32 u323dnr_level)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    u32 dnr_engine;
    u32 dnr_engine_en_num = 1;
    Isp3DNRCompressLevel_e tDnrCompressLevel[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};

    Camera3DNR_GetConfigByLevel(u323dnr_level, &dnr_engine_en_num, tDnrCompressLevel);

    for (dnr_engine = 0; dnr_engine < 1; dnr_engine++)
    {
        if (dnr_engine < dnr_engine_en_num)
            DrvIspDnrEngineTrigger1stFrame(hIsp, dnr_engine, 1);
        else
            DrvIspDnrEngineTrigger1stFrame(hIsp, dnr_engine, 0);
    }
}

void Camera3DNR_SoftwareResetAfter1stFrame(u32 nDevId, u32 u323dnr_level, u32 u32FrameCount, IspInOutAttr_t *ptIspAttr)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    u32 dnr_engine;
    u32 dnr_engine_en_num = 1;
    Isp3DNRCompressLevel_e tDnrCompressLevel[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};

    Camera3DNR_GetConfigByLevel(u323dnr_level, &dnr_engine_en_num, tDnrCompressLevel);

    for (dnr_engine = 0; dnr_engine < 1; dnr_engine++)
    {
        if (dnr_engine < dnr_engine_en_num)
            DrvIspDnrEngineAfter1stFrame(hIsp, dnr_engine, 1, u32FrameCount, ptIspAttr);
        else
            DrvIspDnrEngineAfter1stFrame(hIsp, dnr_engine, 0, u32FrameCount, ptIspAttr);
    }

    DrvIsp3aStatisticConfig(hIsp, ptIspAttr);
    DrvIspSetAfSource(hIsp, &ptIspAttr->u8AfSource);
}

void Camera3DNR_Enable(u32 nDevId, u32 n3DnrLevel, u8 b3DnrBypassEn)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    u32 u32DnrEngineToEnableNum = 0;
    Isp3DNRCompressLevel_e tDnrCompressLevel[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};
    u32 i;

    Camera3DNR_GetConfigByLevel(n3DnrLevel, &u32DnrEngineToEnableNum, tDnrCompressLevel);

    for (i = 0; i < 1; i++)
    {
        DrvIspDnrEngineClockEnable(hIsp, i, 1);
        DrvIspDnrEngineEnable(hIsp, i, ((i < u32DnrEngineToEnableNum) && !b3DnrBypassEn) ? 1 : 0);
        DrvIspTnrEngineEnable(hIsp, (i < u32DnrEngineToEnableNum) ? 1 : 0);
    }
}

inline u8 Camera3DNR_BlockWidth(u8 u8DramID, IspDNRDramRowMode_e RowMode, Isp3DNRCompressLevel_e eCompressLevel, u32 width)
{
    return eIspDNRBlock_128;
}

int Camera3DNR_AllocateBuffer(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, CameraMemAlloctor_t *ptMemAlloc, u32 n3DnrLevel)
{
    u32 u32DnrEngineIndex;
    u32 u32DnrEngineToEnableNum = 0;
    Isp3DNRCompressLevel_e tDnrCompressLevel[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};
    ss_phys_addr_t nPhysAddr = 0;
    void *pVirtAddr;
    ss_miu_addr_t nMiuAddr = 0;
    u32 nReqSize;
    u32 nWidth, nHeight;
    u8 u8DramID;
    char *pName;

    if (!ptDnrAttr || !ptIspAttr)
        return -1;

    ISPMID_CHECK_DEV(pChData->nDevId, -1);

    Camera3DNR_GetConfigByLevel(n3DnrLevel, &u32DnrEngineToEnableNum, tDnrCompressLevel);

    u8DramID = _IspMid_ReadDramId();

    if (IspMid_IsPost3DNR(ptIspAttr->eMode, ptIspAttr->eHdrType))
    {
        if ((ptIspAttr->eIspRotType == eIspRotationType_90) || (ptIspAttr->eIspRotType == eIspRotationType_270) || (ptIspAttr->eIspRotType == eIspRotationType_90_Mirror) || (ptIspAttr->eIspRotType == eIspRotationType_270_Mirror))
        {
            nWidth = ptIspAttr->tCrop.h;
            nHeight = ptIspAttr->tCrop.w;
        }
        else
        {
            nWidth = ptIspAttr->tCrop.w;
            nHeight = ptIspAttr->tCrop.h;
        }
    }
    else
    {
        nWidth = ptIspAttr->u16InWidth;
        nHeight = ptIspAttr->u16InHeight;
    }

    ISPMID_INFO(KERN_WARNING "[%s] W=%d, H=%d\n", __FUNCTION__, nWidth, nHeight);

    ptDnrAttr->u16InWidth = nWidth;
    ptDnrAttr->u16InHeight = nHeight;
    ptDnrAttr->eBayerId = ptIspAttr->eSnrBayerID;
    ptDnrAttr->eCompressLevel = tDnrCompressLevel[0];
    ptDnrAttr->eRowMode = eIspDNRDramRow_2K;
    ptDnrAttr->eBlockWidth = Camera3DNR_BlockWidth(u8DramID, ptDnrAttr->eRowMode, ptDnrAttr->eCompressLevel, ptDnrAttr->u16InWidth);
    ptDnrAttr->ePreHistDS = E_ISP_DNR_PREHIST_DS_1_8;

    if (DrvIsp3DnrRotEngineIsTrue(ptIspAttr->eIspRotType))
    {
        ptDnrAttr->eDataMode = eIspDNRBlockMode;
        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
            ptDnrAttr->bRingMode = 1;
        else
            ptDnrAttr->bRingMode = 0;
    }
    else
    {
        ptDnrAttr->eDataMode = eIspDNRLinearMode;
        ptDnrAttr->bRingMode = 0;
    }

    ptDnrAttr->eRounderSwingEn = E_ISP_DNR_ROUNDER_DSC | E_ISP_DNR_ROUNDER_CE | E_ISP_DNR_ROUNDER_FBC;

    for (u32DnrEngineIndex = 0; u32DnrEngineIndex < u32DnrEngineToEnableNum; u32DnrEngineIndex++)
    {
        if (!pChData->t3dnr_hist_buf[u32DnrEngineIndex].nMiuAddr)
        {
            char stName0[] = "DNR0_INFO1";
            char stName1[] = "DNR1_INFO1";

            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nWidth = ptDnrAttr->u16InWidth;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nHeight = ptDnrAttr->u16InHeight;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nPitch = ptDnrAttr->u16InWidth;
            nReqSize = DrvIsp3dnrGetHistBufSize(ptDnrAttr);
            pName = (pChData->nDevId == 1) ? stName1 : stName0;
            if (CameraAllocDmaBuffer(pChData->nDevId, ptMemAlloc, pName, nReqSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) == -1)
            {
                ISPMID_ERR("[%s] Fail to allocate HIST buffer!!!!!\n", __FUNCTION__);
                return -1;
            }

            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nPhysAddr = nPhysAddr;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].pVirt = pVirtAddr;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nMiuAddr = nMiuAddr;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nBufSize = nReqSize;
            memset(pVirtAddr, 0, nReqSize);
            ptDnrAttr->u32HistBaseAddr = nMiuAddr;
        }

        if (!pChData->t3dnr_ref_buf[u32DnrEngineIndex].nMiuAddr)
        {
            u16 u16AllocBufNum;
            char stName0[] = "DNR0_INFO0";
            char stName1[] = "DNR1_INFO0";

            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nWidth = ptDnrAttr->u16InWidth;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nHeight = ptDnrAttr->u16InHeight;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nPitch = ptDnrAttr->u16InWidth;
            u16AllocBufNum = 1;
            nReqSize = DrvIsp3dnrGetRefBufSize(ptDnrAttr);
            if (!nReqSize)
                return -1;

            pName = (pChData->nDevId == 1) ? stName1 : stName0;
            if (CameraAllocDmaBuffer(pChData->nDevId, ptMemAlloc, pName, nReqSize * u16AllocBufNum, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) == -1)
            {
                ISPMID_ERR("[%s] Fail to allocate REF buffer!!!!!\n", __FUNCTION__);
                return -1;
            }

            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nPhysAddr = nPhysAddr;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].pVirt = pVirtAddr;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nMiuAddr = nMiuAddr;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nBufSize = nReqSize * u16AllocBufNum;
            memset(pVirtAddr, 0, nReqSize * u16AllocBufNum);

            if (DrvIsp3DnrRotEngineIsTrue(ptIspAttr->eIspRotType))
            {
                if (!ptDnrAttr->bRingMode)
                {
                    ptDnrAttr->u32RefBaseRdmaAddr[0] = nMiuAddr;
                    ptDnrAttr->u32RefBaseWdmaAddr[0] = nMiuAddr + nReqSize;
                }
                else
                {
                    ptDnrAttr->u32RefBaseRdmaAddr[0] = nMiuAddr;
                    ptDnrAttr->u32RefBaseWdmaAddr[0] = nMiuAddr;
                    ptDnrAttr->u32RefBaseRdmaAddr[1] = nMiuAddr + nReqSize;
                    ptDnrAttr->u32RefBaseWdmaAddr[1] = nMiuAddr + nReqSize;
                    ptDnrAttr->u32RefBaseRdmaAddr[2] = nMiuAddr;
                    ptDnrAttr->u32RefBaseWdmaAddr[2] = nMiuAddr;
                    ptDnrAttr->u32RefBaseRdmaAddr[3] = nMiuAddr + nReqSize;
                    ptDnrAttr->u32RefBaseWdmaAddr[3] = nMiuAddr + nReqSize;
                }
            }
            else
            {
                ptDnrAttr->u32RefBaseRdmaAddr[0] = nMiuAddr;
                ptDnrAttr->u32RefBaseWdmaAddr[0] = nMiuAddr;
            }
        }

        if (!pChData->t3dnr_motion_buf[u32DnrEngineIndex].nMiuAddr)
        {
            char stName0[] = "DNR0_INFO2";
            char stName1[] = "DNR1_INFO2";

            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nWidth = ptDnrAttr->u16InWidth;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nHeight = ptDnrAttr->u16InHeight;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nPitch = ptDnrAttr->u16InWidth;
            nReqSize = DrvIspTnrGetBufSize(ptDnrAttr);
            if ((IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE) && IspmidLogFlagEnabled(0x10000))
                nReqSize = nReqSize * 2;

            pName = (pChData->nDevId == 1) ? stName1 : stName0;
            if (CameraAllocDmaBuffer(pChData->nDevId, ptMemAlloc, pName, nReqSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) == -1)
            {
                ISPMID_ERR("[%s] Fail to allocate MOT buffer!!!!!\n", __FUNCTION__);
                return -1;
            }

            memset(pVirtAddr, 0, nReqSize);
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nPhysAddr = nPhysAddr;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].pVirt = pVirtAddr;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nMiuAddr = nMiuAddr;
            if ((IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE) && IspmidLogFlagEnabled(0x10000))
            {
                ISPMID_DBG("[%s] TNR PingPong Addr=(0x%llx,0x%llx), Size=(%d,%d)\n", __FUNCTION__, nMiuAddr, nMiuAddr + nReqSize / 2, DrvIspTnrGetBufSize(ptDnrAttr), nReqSize);
                pChData->t3dnr_motion_buf[u32DnrEngineIndex].nBufSize = nReqSize / 2;
            }
            else
            {
                pChData->t3dnr_motion_buf[u32DnrEngineIndex].nBufSize = nReqSize;
            }

            pChData->stMotionAttr.u32MotBaseRdmaAddr[0] = nMiuAddr;
            pChData->stMotionAttr.u32MotBaseWdmaAddr[0] = nMiuAddr;
        }
    }

    if ((ptIspAttr->eIspRotType != eIspRotationType_0) && !pChData->tIspRotBuf.nMiuAddr)
    {
        char stName0[] = "ISP0_TURN";
        char stName1[] = "ISP1_TURN";
        IspRotParam_t stRotParam;

        memset(&stRotParam, 0, sizeof(IspRotParam_t));
        stRotParam.eRotType = ptIspAttr->eIspRotType;
        stRotParam.u16FrameWidth = ptIspAttr->u16InWidth;
        stRotParam.u16FrameHeight = ptIspAttr->u16InHeight;
        stRotParam.u16Fps = ptIspAttr->u32IspRotMaxFps;
        stRotParam.u16ExtraEn = (gbIspRotExtraEn == 0xFFFFFFFF) ? ptIspAttr->bIspRotExtraEn : gbIspRotExtraEn;
        stRotParam.u16SliceRatio = gnIspRotSliceRatio;
        stRotParam.u16ClockRatioBeta = gnIspRotClockRatioBeta;
        stRotParam.u16IsMultiMode = (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE) ? 1 : 0;

        memset(&pChData->tIspRotBuf, 0, sizeof(FrameBufferInfo_t));
        nReqSize = DrvIspRotCalBufSize(&stRotParam, (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_FRAME) ? 1 : 0, 1);
        if (nReqSize)
        {
            pName = (pChData->nDevId == 1) ? stName1 : stName0;
            if (CameraAllocDmaBuffer(pChData->nDevId, ptMemAlloc, pName, nReqSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) == -1)
            {
                ISPMID_ERR("Failed to allocate TURN physical memory, req size = 0x%X\n", nReqSize);
                return -1;
            }

            memset(pVirtAddr, 0, nReqSize);
            pChData->tIspRotBuf.nPhysAddr = nPhysAddr;
            pChData->tIspRotBuf.pVirt = pVirtAddr;
            pChData->tIspRotBuf.nMiuAddr = nMiuAddr;
            pChData->tIspRotBuf.nBufSize = nReqSize;
            pChData->tIspRotBuf.nWidth = ptIspAttr->u16InWidth;
            pChData->tIspRotBuf.nHeight = ptIspAttr->u16InHeight;
            pChData->tIspRotBuf.nPitch = ptIspAttr->u16InWidth;
            stRotParam.u32RotBaseAddr = nMiuAddr;
        }

        memcpy(&pChData->stRotParam, &stRotParam, sizeof(IspRotParam_t));
    }

    return 0;
}

int Camera3DNR_ReleaseBuffer(IspMidChData_t *pChData, MS_BOOL bIs3Dnr, MS_BOOL bIsRot)
{
    u8 i;

    if (bIs3Dnr)
    {
        for (i = 0; i < 1; i++)
        {
            if (pChData->t3dnr_hist_buf[i].nMiuAddr)
            {
                CameraFreeDmaBuffer(pChData->nDevId, pChData->t3dnr_hist_buf[i].nMiuAddr, pChData->t3dnr_hist_buf[i].pVirt, pChData->t3dnr_hist_buf[i].nBufSize);
                memset(&pChData->t3dnr_hist_buf[i], 0, sizeof(FrameBufferInfo_t));
                pChData->stDnrAttr.u32HistBaseAddr = 0;
            }

            if (pChData->t3dnr_ref_buf[i].nMiuAddr)
            {
                CameraFreeDmaBuffer(pChData->nDevId, pChData->t3dnr_ref_buf[i].nMiuAddr, pChData->t3dnr_ref_buf[i].pVirt, pChData->t3dnr_ref_buf[i].nBufSize);
                memset(&pChData->t3dnr_ref_buf[i], 0, sizeof(FrameBufferInfo_t));
                pChData->stDnrAttr.u32RefBaseRdmaAddr[0] = 0;
                pChData->stDnrAttr.u32RefBaseWdmaAddr[0] = 0;
                pChData->stDnrAttr.u32RefBaseRdmaAddr[1] = 0;
                pChData->stDnrAttr.u32RefBaseWdmaAddr[1] = 0;
                pChData->stDnrAttr.u32RefBaseRdmaAddr[2] = 0;
                pChData->stDnrAttr.u32RefBaseWdmaAddr[2] = 0;
                pChData->stDnrAttr.u32RefBaseRdmaAddr[3] = 0;
                pChData->stDnrAttr.u32RefBaseWdmaAddr[3] = 0;
            }

            if (pChData->t3dnr_motion_buf[i].nMiuAddr)
            {
                CameraFreeDmaBuffer(pChData->nDevId, pChData->t3dnr_motion_buf[i].nMiuAddr, pChData->t3dnr_motion_buf[i].pVirt, pChData->t3dnr_motion_buf[i].nBufSize);
                memset(&pChData->t3dnr_motion_buf[i], 0, sizeof(FrameBufferInfo_t));
            }
        }
    }

    if (bIsRot)
    {
        if (pChData->tIspRotBuf.nMiuAddr)
        {
            DrvIspRotReleaseBufSize(&pChData->stRotParam);
            CameraFreeDmaBuffer(pChData->nDevId, pChData->tIspRotBuf.nMiuAddr, pChData->tIspRotBuf.pVirt, pChData->tIspRotBuf.nBufSize);
        }

        memset(&pChData->tIspRotBuf, 0, sizeof(FrameBufferInfo_t));
        pChData->stRotAttr.u32BaseAddr[0] = 0;
        pChData->stRotAttr.u32BaseAddr[1] = 0;
        pChData->stRotAttr.u32BaseAddr[2] = 0;
        pChData->stRotAttr.u32BaseAddr[3] = 0;
    }

    return 0;
}

void Camera3DNR_Init(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, u32 n3DnrLevel)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);
    u32 u32DnrEngineIndex;
    u32 u32DnrEngineToEnableNum = 0;
    Isp3DNRCompressLevel_e tDnrCompressLevel[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};
    IspROTAttr_t stRotAttr;
    u32 nWidth, nHeight;
    IspMotionAttr_t stMottionAttr;

    memset(&stRotAttr, 0, sizeof(IspROTAttr_t));
    memset(&stMottionAttr, 0, sizeof(IspMotionAttr_t));

    Camera3DNR_GetConfigByLevel(n3DnrLevel, &u32DnrEngineToEnableNum, tDnrCompressLevel);

    if ((n3DnrLevel && (ptDnrAttr->eCompressLevel != tDnrCompressLevel[0])) || (DrvIsp3DnrRotEngineIsTrue(ptIspAttr->eIspRotType) && (ptDnrAttr->eDataMode != eIspDNRBlockMode)))
    {
        ISPMID_ERR("%s, line:%d error! level = %d, (%d, %d), ROT = %d, DataMode = %d\n", __FUNCTION__, 2471, n3DnrLevel, ptDnrAttr->eCompressLevel, tDnrCompressLevel[0], DrvIsp3DnrRotEngineIsTrue(ptIspAttr->eIspRotType), ptDnrAttr->eDataMode);
        return;
    }

    if (IspMid_IsPost3DNR(ptIspAttr->eMode, ptIspAttr->eHdrType))
    {
        if ((ptIspAttr->eIspRotType == eIspRotationType_90) || (ptIspAttr->eIspRotType == eIspRotationType_270) || (ptIspAttr->eIspRotType == eIspRotationType_90_Mirror) || (ptIspAttr->eIspRotType == eIspRotationType_270_Mirror))
        {
            nWidth = ptIspAttr->tCrop.h;
            nHeight = ptIspAttr->tCrop.w;
        }
        else
        {
            nWidth = ptIspAttr->tCrop.w;
            nHeight = ptIspAttr->tCrop.h;
        }
    }
    else
    {
        nWidth = ptIspAttr->u16InWidth;
        nHeight = ptIspAttr->u16InHeight;
    }

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        ptDnrAttr->eRounderSwingEn |= E_ISP_DNR_ROUNDER_DSC;
    else
        ptDnrAttr->eRounderSwingEn &= ~E_ISP_DNR_ROUNDER_DSC;

    ptDnrAttr->u8Rounder = (pChData->nFrameCount & 0x1) ? 1 : 2;

    for (u32DnrEngineIndex = 0; u32DnrEngineIndex < u32DnrEngineToEnableNum; u32DnrEngineIndex++)
    {
        if (!pChData->t3dnr_hist_buf[u32DnrEngineIndex].nPhysAddr || !pChData->t3dnr_ref_buf[u32DnrEngineIndex].nPhysAddr || (pChData->t3dnr_hist_buf[u32DnrEngineIndex].nWidth < nWidth)
            || (pChData->t3dnr_hist_buf[u32DnrEngineIndex].nHeight < nHeight) || (pChData->t3dnr_ref_buf[u32DnrEngineIndex].nWidth < nWidth)
            || (pChData->t3dnr_ref_buf[u32DnrEngineIndex].nHeight < nHeight))
        {
            ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 2517);
            continue;
        }

        DrvIspDnrEngineInit(hIsp, u32DnrEngineIndex, ptDnrAttr);

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
            DrvIsp3dnrAutoSwingRounderEnable(hIsp, 1);
        else
            DrvIsp3dnrManualSwingRounderEnable(hIsp, pChData->tDbgInfo.nContextSwitch & 0x1);
    }

    stRotAttr.u8MiuReqNum = DrvIspRotGetMiuReqNum();
    stRotAttr.eRotType = ptIspAttr->eIspRotType;
    stRotAttr.u16InWidth = ptDnrAttr->u16InWidth;
    stRotAttr.u16InHeight = ptDnrAttr->u16InHeight;
    stRotAttr.eBitDepth = (ptDnrAttr->eCompressLevel == eIsp3DNRCompressLevel_0) ? eIspDNRBitDepth_12 : eIspDNRBitDepth_8;
    stRotAttr.eDataMode = ptDnrAttr->eDataMode;
    stRotAttr.eRowMode = ptDnrAttr->eRowMode;
    stRotAttr.eBlockWidth = ptDnrAttr->eBlockWidth;
    stRotAttr.u8MiuReqCycle = 0x40;
    stRotAttr.bRingMode = ptDnrAttr->bRingMode;

    if (DrvIsp3DnrRotEngineIsTrue(stRotAttr.eRotType))
    {
        if (stRotAttr.bRingMode)
        {
            int i, j;

            if (IspMid_IsPost3DNR(ptIspAttr->eMode, ptIspAttr->eHdrType))
                j = 3;
            else
                j = 0;

            for (i = 0; i < 4; i++)
            {
                stRotAttr.u32BaseAddr[i] = ptDnrAttr->u32RefBaseWdmaAddr[j];
                j++;
                if (j == 4)
                    j = 0;
            }
        }
        else
        {
            stRotAttr.u32BaseAddr[0] = ptDnrAttr->u32RefBaseRdmaAddr[0];
        }
    }

    pChData->stRotAttr = stRotAttr;
    DrvIspRotEngineInitEx(pChData->nDevId, hIsp, &stRotAttr, &pChData->stRotParam);

    if (DrvIsp3DnrRotEngineIsTrue(ptIspAttr->eIspRotType) && !ptDnrAttr->bRingMode)
    {
        ss_miu_addr_t u32SwapAddr = ptDnrAttr->u32RefBaseWdmaAddr[0];

        ptDnrAttr->u32RefBaseWdmaAddr[0] = ptDnrAttr->u32RefBaseRdmaAddr[0];
        ptDnrAttr->u32RefBaseRdmaAddr[0] = u32SwapAddr;
    }

    {
        int i;

        stMottionAttr.bDnrEnable = u32DnrEngineToEnableNum ? 1 : 0;
        stMottionAttr.eRotType = ptIspAttr->eIspRotType;
        stMottionAttr.u16InWidth = ptDnrAttr->u16InWidth;
        stMottionAttr.u16InHeight = ptDnrAttr->u16InHeight;
        stMottionAttr.u8WdmaMiuReqNum = 0x20;
        stMottionAttr.u8WdmaMiuReqCycle = 0x40;
        stMottionAttr.u8RdmaMiuReqNum = DrvIspMotionRdmaGetMiuReqNum();
        stMottionAttr.u8RdmaMiuReqCycle = 0x40;
        stMottionAttr.bRingMode = ptDnrAttr->bRingMode;

        if (stMottionAttr.bRingMode)
        {
            for (i = 0; i < 4; i++)
            {
                stMottionAttr.u32MotBaseWdmaAddr[i] = pChData->stMotionAttr.u32MotBaseWdmaAddr[i];
                stMottionAttr.u32MotBaseRdmaAddr[i] = pChData->stMotionAttr.u32MotBaseRdmaAddr[i];
            }
        }
        else
        {
            stMottionAttr.u32MotBaseWdmaAddr[0] = pChData->stMotionAttr.u32MotBaseWdmaAddr[0];
            stMottionAttr.u32MotBaseRdmaAddr[0] = pChData->stMotionAttr.u32MotBaseRdmaAddr[0];
        }

        pChData->stMotionAttr = stMottionAttr;

        if ((IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE) && IspmidLogFlagEnabled(0x10000))
        {
            if (pChData->tDbgInfo.nContextSwitch & 0x1)
            {
                stMottionAttr.u32MotBaseWdmaAddr[0] = pChData->stMotionAttr.u32MotBaseWdmaAddr[0];
                stMottionAttr.u32MotBaseRdmaAddr[0] = pChData->stMotionAttr.u32MotBaseRdmaAddr[0] + pChData->t3dnr_motion_buf[0].nBufSize;
            }
            else
            {
                stMottionAttr.u32MotBaseWdmaAddr[0] = pChData->stMotionAttr.u32MotBaseWdmaAddr[0] + pChData->t3dnr_motion_buf[0].nBufSize;
                stMottionAttr.u32MotBaseRdmaAddr[0] = pChData->stMotionAttr.u32MotBaseRdmaAddr[0];
            }
        }

        DrvIspTnrEngineInit(hIsp, &stMottionAttr, ptDnrAttr->eCompressLevel);

        if ((IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE) && pChData->n3DnrLevel)
            DrvIspTnrEngineUpdate(hIsp, ptDnrAttr->eCompressLevel, pChData->nFrameCount);
    }
}

void Camera3DNR_DeInit(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);
    u32 i;

    for (i = 0; i < 1; i++)
    {
        DrvIspDnrEngineDeInit(hIsp, i);
        DrvIspDnrEngineClockEnable(hIsp, i, 0);
    }

    DrvIspRotEngineDeInit(hIsp);
    DrvIspTnrEngineDeInit(hIsp);
    DrvIspNeEngineDeInit(hIsp);
}

int CameraIsp_StatisticsAllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp;

    if (!pOpenAttr || !pChData)
        return -1;

    ISPMID_CHECK_DEV(pChData->nDevId, -1);

    hIsp = DrvIspGetHandle(pChData->nDevId);

    if (!pChData->tHwStatisticsBufPoolInfo.nMiuAddr && !pChData->hHwStatisticsBufPoolHandler)
    {
        ss_phys_addr_t nPhysAddr = 0;
        void *pVirtAddr;
        ss_miu_addr_t nMiuAddr = 0;
        u16 u16StatisticsBuffNum;
        u32 nReqSize;
        u8 u8CacheEn = 0;
        u32 u32HwBufSizeAligned;
        char stName0[] = "ISP0_STATIS";
        char stName1[] = "ISP1_STATIS";
        char *pName;

        if (pOpenAttr->ptMemAlloc)
            u8CacheEn = 1;

        memset(&pChData->tRefStatisticsBuf, 0, sizeof(IspAllStats_t));
        u32HwBufSizeAligned = ((DrvIspGetHwStatisticsBufferSize() + 15) / 16) * 16;
        if (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_FRAME)
            u16StatisticsBuffNum = 8;
        else
            u16StatisticsBuffNum = 2;
        nReqSize = u32HwBufSizeAligned * u16StatisticsBuffNum;

        pName = (pChData->nDevId == 1) ? stName1 : stName0;
        if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, pName, nReqSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, u8CacheEn) == 0)
        {
            if (pVirtAddr)
                memset(pVirtAddr, 0, nReqSize);
            else
                ISPMID_ERR("[%s] Virt ERROR after CameraAllocDmaBuffer, Virt=0x%p, Miu=0x%llx, Phys=0x%llx", __FUNCTION__, pVirtAddr, nMiuAddr, nPhysAddr);

            pChData->tHwStatisticsBufPoolInfo.pVirt = pVirtAddr;
            pChData->tHwStatisticsBufPoolInfo.nPhysAddr = nPhysAddr;
            pChData->tHwStatisticsBufPoolInfo.nMiuAddr = nMiuAddr;
            pChData->tHwStatisticsBufPoolInfo.nBufSize = nReqSize;
            pChData->tHwStatisticsBufPoolInfo.nWidth = 0;
            pChData->tHwStatisticsBufPoolInfo.nHeight = 0;
            pChData->tHwStatisticsBufPoolInfo.nPitch = 0;

            pChData->hHwStatisticsBufPoolHandler = BufPoolInit(u16StatisticsBuffNum, u32HwBufSizeAligned, nPhysAddr, pVirtAddr, nMiuAddr);
            if (!pChData->hHwStatisticsBufPoolHandler)
            {
                memset(&pChData->tHwStatisticsBufPoolInfo, 0, sizeof(FrameBufferInfo_t));
                pChData->hHwStatisticsBufPoolHandler = NULL;
                CamOsPanic("StatisticsAllocateBuffer Fail by BufPoolInit is NULL; BUG_ON(1)");
                return -1;
            }

            if (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_SINGLE)
            {
                BufHandle hStatsBuf = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);

                pChData->hHwStatisticsBufHandler = hStatsBuf;
                DrvIspAssignHwStatisticsBuffer(hIsp, BufGetMiuAddr(hStatsBuf), BufGetVirtAddr(hStatsBuf), BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler), u8CacheEn);
                pChData->hRefStatisticsBufHandler = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);
                DrvIspAssignStatisticsBufInfo(hIsp, BufGetVirtAddr(pChData->hRefStatisticsBufHandler), &pChData->tRefStatisticsBuf);
            }
        }
        else
        {
            memset(&pChData->tHwStatisticsBufPoolInfo, 0, sizeof(FrameBufferInfo_t));
            pChData->hHwStatisticsBufPoolHandler = NULL;
            CamOsPanic("StatisticsAllocateBuffer Fail by ISP_STAT is NULL; BUG_ON(1)");
            return -1;
        }
    }

    return 0;
}

int CameraIsp_StatisticsReleaseBuffer(IspMidChData_t *pChData)
{
    if (!pChData)
        return -1;

    if (pChData->hHwStatisticsBufPoolHandler)
    {
        BufPoolRelease(pChData->hHwStatisticsBufPoolHandler);
        pChData->hHwStatisticsBufPoolHandler = NULL;
    }

    if (pChData->tHwStatisticsBufPoolInfo.nMiuAddr)
    {
        CameraFreeDmaBuffer(pChData->nDevId, pChData->tHwStatisticsBufPoolInfo.nMiuAddr, pChData->tHwStatisticsBufPoolInfo.pVirt, pChData->tHwStatisticsBufPoolInfo.nBufSize);
        memset(&pChData->tHwStatisticsBufPoolInfo, 0, sizeof(FrameBufferInfo_t));
    }

    return 0;
}

int CameraMload_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    if (!pOpenAttr || !pChData)
        return -1;

    ISPMID_CHECK_DEV(pChData->nDevId, -1);

    if (IspmidLogFlagEnabled(0x2))
        ISPMID_DBG("[%s][0x%x]Sz=0x%x\n", __FUNCTION__, (u32)pOpenAttr->ptMemAlloc, IspMLoadGetLayoutSize());

    IspMLoadSetMemAllocator((MloadMemAllocator_t *)pOpenAttr->ptMemAlloc);
    pChData->hMload = IspMLoadInit(pChData->nDevId);
    if (!pChData->hMload)
    {
        ISPMID_ERR("Mload IspMLoadInit FAIL.\n");
        return -1;
    }

    if (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_SINGLE)
    {
        pChData->nMloadBufID = IspMLoadNextFrame(pChData->hMload);
        if (pChData->nMloadBufID == -1)
        {
            ISPMID_ERR("Mload out of memory.\n");
            CamOsPanic("CameraMload_Init Fail by Memory allocate is FAIL; BUG_ON(1)");
            return -1;
        }
    }

    return 0;
}

int CameraMload_DeInit(IspMidChData_t *pChData)
{
    if (!pChData)
        return -1;

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) && (pChData->nMloadBufID >= 0))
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
            if ((pChData->tSrAeFNx10Info.max == 0) && (pChData->tSrAeFNx10Info.min == 0) && (pChData->tSrAeFNx10Info.nAEFnDelay == 0))
                pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff = uMaxSG - 1;
            else
                pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff = pChData->tSrAeFNx10Info.nAEFnDelay;
            ISPMID_INFO(KERN_WARNING "[Ch%d] nAEFnDelay = %d", nSerialCh, pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff);
        }
        else
        {
            pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff = 0;
            pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff = 0;
            pChData->tIsp_3A_FrameCnt.uIspGainFrmCntDiff = 1;
            pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff = 1;
            ISPMID_DBG("\n[%s] Fixed uAeFNx10FrmCntDiff = %d", __FUNCTION__, pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff);
        }
    }

    pChData->tIsp_3A_FrameCnt.uApplyIQFrmCntDiff = 1;
    CameraIsp_GetStatusCus3A(pChData->nDevId, nSerialCh, &stCus3AEn);

    pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal = 3;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe = 7;
    pChData->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames = 3;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAwb = 7;
    pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoIq = pChData->bInject3AEn ? 7 : 1;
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
    pChData->u32ApplyDGainCnt = 0;
    pChData->u32ApplyDGainLostCnt = 0;
    pChData->u32MloadProcCnt = 0;
    pChData->u32MloadLostCnt = 0;
}

inline int CameraIspAlgo_GetAeHdrModeBySensorGainShutter(u32 u32ae_gain_ctl_num, u32 u32ae_shutter_ctl_num, MS_U8 eRunningMode, MS_U8 *pu8hdr_mode)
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

inline int CameraIspAlgo_DoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param)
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

    memset(&tSensorLongShutterInfo, 0, sizeof(SensorShutterInfo_t));
    nSnrLongGainMin = nSnrLongGainMax = 0;

    if (!pChData || !ptSensorShutterInfo)
    {
        ISPMID_DBG("%s, line:%d error!\n", __FUNCTION__, 3120);
        return -1;
    }

    if (nVifCh > 12)
    {
        ISPMID_DBG("%s, line:%d error!\n", __FUNCTION__, 3126);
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

u32 _IspGetDelayValidStatsFrame(IspMidChData_t *pChData)
{
    u32 u32DelayValidStatsFrame = 0;

    if (IspMid_IsSensorBindExist(pChData->nSensorID))
        u32DelayValidStatsFrame = (pChData->tSrInfo.nAEGainDelay < pChData->tSrInfo.nAEShutterDelay) ? pChData->tSrInfo.nAEShutterDelay : pChData->tSrInfo.nAEGainDelay;

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME)
        u32DelayValidStatsFrame += 2;

    if (IspMid_IsPreRotMode(pChData->tIspAttr.eIspRotType))
        u32DelayValidStatsFrame += 1;

    u32DelayValidStatsFrame += 1;

    ISPMID_DBG("[ValidStatsFrame] snr=%d, w=%d, f=%d\n", pChData->nSensorID, pChData->nIspChWdmaID, u32DelayValidStatsFrame);

    return u32DelayValidStatsFrame;
}

void CameraIspAlgo_3A_IQ_Init(IspMidChData_t *pChData, u32 nSerialCh, SensorShutterInfo_t *pShutterInfo, u32 GainMinInfo, u32 GainMaxInfo, u32 IspGainMax, u32 FPSInfo, u16 IQWidth, u16 IQHeight, u16 Rgain, u16 Ggain, u16 Bgain)
{
    AeInitParam_t tAeInit;
    AeInput_t *pAeInput = &g_IspAlgoInput[pChData->nDevId].ae;
    SensorShutterInfo_t ShutterHdrLongInfo = {0};
    u32 GainHdrLongMinInfo = 0, GainHdrLongMaxInfo = 0;
    unsigned int nVifCh;
    u32 nSensorPlaneMode = 0;
    AwbInput_t *pAwbInput = &g_IspAlgoInput[pChData->nDevId].awb;
    IqInput_t *pIqInput = &g_IspAlgoInput[pChData->nDevId].iq;
    u32 uloop;
    IQDEBUG_t tTempInitIqDbg =
    {
        1, 0, 0, 0, 0, 16, 0, 0, 16, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        10, 45, 63, 71, 150, 200, 0, 0,
    };

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    tAeInit.FNx10 = 18;
    tAeInit.Size = sizeof(AeInitParam_t);
    tAeInit.fps = FPSInfo;
    tAeInit.isp_gain = 1024;
    tAeInit.isp_gain_max = IspGainMax;
    tAeInit.sensor_gain = 1024;
    tAeInit.sensor_id[0] = 0;
    tAeInit.shutter = 300;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    if (DrvSensorGetPlaneMode(pChData->nSensorID, &nSensorPlaneMode))
        nSensorPlaneMode = 0;

    if (nSensorPlaneMode)
    {
        if (IspMid_IsSensorBindExist(pChData->nSensorID))
        {
            if (DrvSensorGetShutterInfo(nVifCh + CameraIsp_GetVifHdrChOffset(), &ShutterHdrLongInfo) || DrvSensorGetAEMinMaxGain(nVifCh + CameraIsp_GetVifHdrChOffset(), &GainHdrLongMinInfo, &GainHdrLongMaxInfo))
            {
                ISPMID_ERR("[%s] Warning!!! DrvSensorGet VifCh=%d SnrId=%d, WdmaId=%d FAIL!!!\n", __FUNCTION__, nVifCh + CameraIsp_GetVifHdrChOffset(), pChData->nSensorID, pChData->nIspChWdmaID);
                return;
            }
        }

        tAeInit.sensor_gain_min = GainHdrLongMinInfo;
        tAeInit.sensor_gain_max = GainHdrLongMaxInfo;
        tAeInit.shutter_min = ShutterHdrLongInfo.min / 1000;
        tAeInit.shutter_max = ShutterHdrLongInfo.max / 1000;
        tAeInit.shutter_step = ShutterHdrLongInfo.step;
        tAeInit.sensor_gainHDRShort_min = GainMinInfo;
        tAeInit.sensor_gainHDRShort_max = GainMaxInfo;
        tAeInit.shutterHDRShort_min = pShutterInfo->min / 1000;
        tAeInit.shutterHDRShort_max = pShutterInfo->max / 1000;
        tAeInit.shutterHDRShort_step = pShutterInfo->step;
    }
    else
    {
        tAeInit.sensor_gain_min = GainMinInfo;
        tAeInit.sensor_gain_max = GainMaxInfo;
        tAeInit.shutter_min = pShutterInfo->min / 1000;
        tAeInit.shutter_max = pShutterInfo->max / 1000;
        tAeInit.shutter_step = pShutterInfo->step;
        tAeInit.sensor_gainHDRShort_min = 0;
        tAeInit.sensor_gainHDRShort_max = 0;
        tAeInit.shutterHDRShort_min = 0;
        tAeInit.shutterHDRShort_max = 0;
        tAeInit.shutterHDRShort_step = 0;
    }

    if (nSensorPlaneMode)
    {
        DrvSensorGetUs(nVifCh + CameraIsp_GetVifHdrChOffset(), &tAeInit.shutter);
        DrvSensorGetGain(nVifCh + CameraIsp_GetVifHdrChOffset(), &tAeInit.sensor_gain);
    }
    else
    {
        DrvSensorGetUs(nVifCh, &tAeInit.shutter);
        DrvSensorGetGain(nVifCh, &tAeInit.sensor_gain);
    }

    tAeInit.u32SensorDelayValidStatsFrame = _IspGetDelayValidStatsFrame(pChData);

    pChData->tAe.tAeDbg.AE_DEBUG_ENABLE_AE = 1;
    pChData->tAe.tAeDbg.AE_DEBUG_LEVEL = 0;
    pAeInput->tAEDebug = &pChData->tAe.tAeDbg;
    pAeInput->AvgBlkX = 32;
    pAeInput->AvgBlkY = 32;
    pChData->tAe.tAeOutput.FNx10 = 18;
    pChData->tAe.tAeOutput.CurYx10 = 100;
    pChData->tAe.tAeOutput.Shutter = 300;
    pChData->tAe.tAeOutput.SensorGain = 1024;
    pChData->tAe.tAeOutput.IspGain = 1024;
    pChData->tAe.tAeOutput.ShutterHDR = 30;
    pChData->tAe.tAeOutput.SensorGainHDR = 1024;
    pChData->tAe.tAeOutput.IspGainHDR = 1024;

    ISPMID_INFO(KERN_WARNING "AeInit ==> Init Fps = %4u\n", tAeInit.fps);

    pChData->tAe.hAe = DrvAeInit(pChData->sIspCfgDbgHnd, &tAeInit, pAeInput, &pChData->tAe.tAeOutput);

    pChData->tAwb.tAwbDbg.AWB_DEBUG_AWB_ENABLE = 1;
    pChData->tAwb.tAwbDbg.AWB_DEBUG_LEVEL = 0;
    pAwbInput->tAWBDebug = &pChData->tAwb.tAwbDbg;

    if ((Rgain >= 0x400) && (Rgain < 0x2000) && (Ggain >= 0x400) && (Ggain < 0x2000) && (Bgain >= 0x400) && (Bgain < 0x2000))
    {
        pAwbInput->InitRgain = Rgain;
        pAwbInput->InitGgain = Ggain;
        pAwbInput->InitBgain = Bgain;
    }
    else
    {
        pAwbInput->InitRgain = 0x400;
        pAwbInput->InitGgain = 0x400;
        pAwbInput->InitBgain = 0x400;
    }

    pChData->tAwb.hAwb = DrvAwbInit(pChData->sIspCfgDbgHnd, pAwbInput, &pChData->tAwb.tAwbOutput);

    if (!(pChData->nCtrlFlag & 0x20))
    {
        pChData->tAwb.tAwbOutput.tGain.nRgain = 0x400;
        pChData->tAwb.tAwbOutput.tGain.nGrgain = 0x400;
        pChData->tAwb.tAwbOutput.tGain.nGbgain = 0x400;
        pChData->tAwb.tAwbOutput.tGain.nBgain = 0x400;
    }

    pChData->ntIq_active_index = 0;
    memcpy(&pChData->tIq[0].tIqDbg, &tTempInitIqDbg, sizeof(IQDEBUG_t));

    pIqInput->nSize = sizeof(IqInput_t);
    pIqInput->nTotalGain = 1024;
    pIqInput->nIspGain = pChData->tAe.tAeOutput.IspGain;
    pIqInput->nIspGainHDR = pChData->tAe.tAeOutput.IspGainHDR;
    pIqInput->nChipTemp = 36;
    pIqInput->nSensorTemp = 36;
    pIqInput->nColorTemp = 5800;
    pIqInput->nAwbRx1024 = 1024;
    pIqInput->nAwbGx1024 = 1024;
    pIqInput->nAwbBx1024 = 1024;
    pIqInput->nWdrRatiox1024 = 1024;
    pIqInput->nIrindex = 0;
    pIqInput->nCropSizeW = IQWidth;
    pIqInput->nCropSizeH = IQHeight;
    pIqInput->nAvgBlkX = 16;
    pIqInput->nAvgBlkY = 16;
    pIqInput->tAvgs = NULL;
    pIqInput->pHdrStats = NULL;
    pIqInput->nMultiLS_CaliCCMUpdate = MS_FALSE;
    pIqInput->nMultiLS_CaliCCM[0] = 1024;
    pIqInput->nMultiLS_CaliCCM[1] = 0;
    pIqInput->nMultiLS_CaliCCM[2] = 0;
    pIqInput->nMultiLS_CaliCCM[3] = 0;
    pIqInput->nMultiLS_CaliCCM[4] = 1024;
    pIqInput->nMultiLS_CaliCCM[5] = 0;
    pIqInput->nMultiLS_CaliCCM[6] = 0;
    pIqInput->nMultiLS_CaliCCM[7] = 0;
    pIqInput->nMultiLS_CaliCCM[8] = 1024;
    pIqInput->tIQDebug = &pChData->tIq[0].tIqDbg;
    pIqInput->pNE0 = &pChData->IqNE0;
    pIqInput->pDefog = &pChData->Defog;
    pIqInput->pHDRDyn = &pChData->IqHDR;

    if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && (pChData->nCtrlFlag & 0x2))
    {
        pIqInput->nMode = IQ_MODE_YUV;
    }
    else if (IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId))
    {
        pIqInput->nMode = IQ_MODE_RGBIR;
    }
    else if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        pIqInput->nMode = IQ_MODE_HDR;
    }
    else if (IspMid_IsHdrType((CameraHDRType_e)pChData->tIspAttr.eHdrType))
    {
        pIqInput->nMode = IQ_MODE_HDR_EMBED;
    }
    else
    {
        pIqInput->nMode = IQ_MODE_NORMAL;
    }

    pChData->tIq[0].hIq = IqInit(pChData->sIspCfgDbgHnd, pIqInput, &pChData->tIq[0].tIqOutput);

    memset(&pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg, 0, sizeof(pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg));
    pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.r_gain = pChData->tAwb.tAwbOutput.tGain.nRgain;
    pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.gr_gain = pChData->tAwb.tAwbOutput.tGain.nGrgain;
    pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.gb_gain = pChData->tAwb.tAwbOutput.tGain.nGbgain;
    pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.b_gain = pChData->tAwb.tAwbOutput.tGain.nBgain;

    for (uloop = (pChData->ntIq_active_index + 1) % 3; uloop < 3; uloop++)
    {
        memcpy(&pChData->tIq[uloop], &pChData->tIq[pChData->ntIq_active_index], sizeof(IqInfo_t));
    }
}

inline void CameraIspAlgo_3A_IQ_DeInit(IspMidChData_t *pChData)
{
    u32 uloop;

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    DrvAeRelease(pChData->tAe.hAe);
    pChData->tAe.hAe = NULL;
    DrvAwbRelease(pChData->tAwb.hAwb);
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

inline void CameraIspAlgo_SnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
}

inline void CameraIspAlgo_RoseSnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
}

void CameraIspAlgo_IQ_SizeConfig(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    MS_CAM_MIRRORFLIPTYPE tMirrorFlipType;
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);
    MS_U8 u8IsEnableROT;

    u8IsEnableROT = ((ptIspAttr->eIspRotType == eIspRotationType_90) || (ptIspAttr->eIspRotType == eIspRotationType_270) || (ptIspAttr->eIspRotType == eIspRotationType_90_Mirror) || (ptIspAttr->eIspRotType == eIspRotationType_270_Mirror)) ? 1 : 0;
    DrvIspInitCfgCameraOpen(hIsp, ptIspAttr->u16IQWidth, ptIspAttr->u16IQHeight, u8IsEnableROT);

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
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);

    if (hIsp)
        DrvIsp3aStatisticConfig(hIsp, ptIspAttr);
}

void CameraIspAlgo_3A_StatisticDeInit(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);

    if (hIsp)
        DrvIsp3aStatisticDisable(hIsp);
}

int CameraIspAlgo_WDR_AllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, u32 nWidth, u32 nHeight)
{
    ss_phys_addr_t nPhysAddr = 0;
    void *pVirtAddr = NULL;
    ss_miu_addr_t nMiuAddr = 0;
    u32 nReqSize;
    char pName[16];

    if (!pChData)
    {
        ISPMID_ERR("%s ch data:NULL\n", __FUNCTION__);
        return -1;
    }

    memset(&pChData->tIspWdrBuf, 0, sizeof(FrameBufferInfo_t));
    nReqSize = DrvIspWdrGetBigBufSize();
    strcpy(pName, (pChData->nDevId == 1) ? "ISP1_WDR0" : "ISP0_WDR0");
    if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, pName, nReqSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) == -1)
    {
        ISPMID_ERR("Failed to allocate WDR BIG physical memory, req size = 0x%X\n", nReqSize);
        return -1;
    }
    memset(pVirtAddr, 0, nReqSize);
    pChData->tIspWdrBuf.pVirt = pVirtAddr;
    pChData->tIspWdrBuf.nPhysAddr = nPhysAddr;
    pChData->tIspWdrBuf.nMiuAddr = nMiuAddr;
    pChData->tIspWdrBuf.nBufSize = nReqSize;
    pChData->tIspWdrBuf.nWidth = nWidth;
    pChData->tIspWdrBuf.nHeight = nHeight;
    pChData->tIspWdrBuf.nPitch = 0;

    memset(&pChData->tIspWdrSmaBuf, 0, sizeof(FrameBufferInfo_t));
    nReqSize = DrvIspWdrGetSmallBufSize();
    strcpy(pName, (pChData->nDevId == 1) ? "ISP1_WDR1" : "ISP0_WDR1");
    if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, pName, nReqSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) == -1)
    {
        ISPMID_ERR("Failed to allocate WDR SMAl physical memory, req size = 0x%X\n", nReqSize);
        return -1;
    }
    memset(pVirtAddr, 0, nReqSize);
    pChData->tIspWdrSmaBuf.pVirt = pVirtAddr;
    pChData->tIspWdrSmaBuf.nPhysAddr = nPhysAddr;
    pChData->tIspWdrSmaBuf.nMiuAddr = nMiuAddr;
    pChData->tIspWdrSmaBuf.nBufSize = nReqSize;
    pChData->tIspWdrSmaBuf.nWidth = nWidth;
    pChData->tIspWdrSmaBuf.nHeight = nHeight;
    pChData->tIspWdrSmaBuf.nPitch = 0;

    return 0;
}

int CameraIspAlgo_WDR_ReleaseBuffer(IspMidChData_t *pChData)
{
    if (pChData->tIspWdrBuf.nMiuAddr)
        CameraFreeDmaBuffer(pChData->nDevId, pChData->tIspWdrBuf.nMiuAddr, pChData->tIspWdrBuf.pVirt, pChData->tIspWdrBuf.nBufSize);
    memset(&pChData->tIspWdrBuf, 0, sizeof(FrameBufferInfo_t));

    if (pChData->tIspWdrSmaBuf.nMiuAddr)
        CameraFreeDmaBuffer(pChData->nDevId, pChData->tIspWdrSmaBuf.nMiuAddr, pChData->tIspWdrSmaBuf.pVirt, pChData->tIspWdrSmaBuf.nBufSize);
    memset(&pChData->tIspWdrSmaBuf, 0, sizeof(FrameBufferInfo_t));

    return 0;
}

void CameraIspAlgo_WDR_Init(IspMidChData_t *pChData, u32 nWidth, u32 nHeight)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);

    if (!pChData || !hIsp)
    {
        ISPMID_ERR("%s ch data:NULL\n", __FUNCTION__);
        return;
    }

    if (!pChData->tIspWdrBuf.nPhysAddr || !pChData->tIspWdrBuf.nMiuAddr)
    {
        ISPMID_ERR("[%s] WDR BIG Addr is NULL.\n", __FUNCTION__);
        return;
    }
    DrvIspWdrSetBigBaseAddr(hIsp, pChData->tIspWdrBuf.nMiuAddr);

    if (!pChData->tIspWdrSmaBuf.nPhysAddr || !pChData->tIspWdrSmaBuf.nMiuAddr)
    {
        ISPMID_ERR("[%s] WDR SMA Addr is NULL.\n", __FUNCTION__);
        return;
    }
    DrvIspWdrSetSmallBaseAddr(hIsp, pChData->tIspWdrSmaBuf.nMiuAddr);

    DrvIspWdrSetLocalSizeEX(hIsp, nWidth, nHeight, 3, 3);
    DrvIspWdrMultipleFrameEnable(hIsp, (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE) ? 1 : 0);

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
    {
        if (pChData->nFrameCount < 2)
            DrvIspWdrTrigger1stFrame(hIsp);
    }
    else
    {
        if (pChData->tDbgInfo.nContextSwitch < 2)
            DrvIspWdrTrigger1stFrame(hIsp);
    }
}

inline void CameraIspAlgo_WDR_DeInit(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);

    if (!pChData || !hIsp)
    {
        ISPMID_ERR("%s ch data:NULL\n", __FUNCTION__);
        return;
    }

    DrvIspWdrSetBigBaseAddr(hIsp, 0);
    DrvIspWdrSetSmallBaseAddr(hIsp, 0);
    DrvIspWdrSetLocalSizeEX(hIsp, 0, 0, 3, 3);
    DrvIspWdrMultipleFrameEnable(hIsp, 0);
}

inline void CameraIspAlgo_3A_ConfigBackup(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (pChData && (pChData->nFlagCus3A & 0x10))
    {
        tIspAttr_Backup[nSerialCh].u8AfSource = ptIspAttr->u8AfSource;
        tIspAttr_Backup[nSerialCh].tAfWin = ptIspAttr->tAfWin;
        tIspAttr_Backup[nSerialCh].tAfFilterAttr = ptIspAttr->tAfFilterAttr;
        tIspAttr_Backup[nSerialCh].tAfFilterSq = ptIspAttr->tAfFilterSq;
        tIspAttr_Backup[nSerialCh].tAfYParam = ptIspAttr->tAfYParam;
        tIspAttr_Backup[nSerialCh].tAfYMap = ptIspAttr->tAfYMap;
        tIspAttr_Backup[nSerialCh].tAfLdg = ptIspAttr->tAfLdg;
        tIspAttr_Backup[nSerialCh].tAfBNR = ptIspAttr->tAfBNR;
        tIspAttr_Backup[nSerialCh].tAfPreFilter = ptIspAttr->tAfPreFilter;
        tIspAttr_Backup[nSerialCh].tAfFirFilter = ptIspAttr->tAfFirFilter;
        tIspAttr_Backup[nSerialCh].tAfPeakMode = ptIspAttr->tAfPeakMode;
        tIspAttr_Backup[nSerialCh].tAfGMode = ptIspAttr->tAfGMode;
        tIspAttr_Backup[nSerialCh].bAfBackup = 1;
    }
}

inline void CameraIspAlgo_3A_ConfigRestore(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (pChData && (ptIspAttr->bCameraReOpen == 1))
    {
        if ((pChData->nFlagCus3A & 0x10) && (tIspAttr_Backup[nSerialCh].bAfBackup == 1))
        {
            ptIspAttr->u8AfSource = tIspAttr_Backup[nSerialCh].u8AfSource;
            ptIspAttr->tAfWin = tIspAttr_Backup[nSerialCh].tAfWin;
            ptIspAttr->tAfFilterAttr = tIspAttr_Backup[nSerialCh].tAfFilterAttr;
            ptIspAttr->tAfFilterSq = tIspAttr_Backup[nSerialCh].tAfFilterSq;
            ptIspAttr->tAfYParam = tIspAttr_Backup[nSerialCh].tAfYParam;
            ptIspAttr->tAfYMap = tIspAttr_Backup[nSerialCh].tAfYMap;
            ptIspAttr->tAfLdg = tIspAttr_Backup[nSerialCh].tAfLdg;
            ptIspAttr->tAfBNR = tIspAttr_Backup[nSerialCh].tAfBNR;
            ptIspAttr->tAfPreFilter = tIspAttr_Backup[nSerialCh].tAfPreFilter;
            ptIspAttr->tAfFirFilter = tIspAttr_Backup[nSerialCh].tAfFirFilter;
            ptIspAttr->tAfPeakMode = tIspAttr_Backup[nSerialCh].tAfPeakMode;
            ptIspAttr->tAfGMode = tIspAttr_Backup[nSerialCh].tAfGMode;
            tIspAttr_Backup[nSerialCh].bAfBackup = 0;
        }
    }
}

inline void CameraIspAlgo_3A_ConfigCheck(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (pChData && pChData->bChEnabled)
    {
        ptIspAttr->bCameraReOpen = 1;
        if (pChData->nFlagCus3A & 0x10)
        {
            ptIspAttr->tAfWin.u32InWidth = ptIspAttr->tCrop.w;
            ptIspAttr->tAfWin.u32InHeight = ptIspAttr->tCrop.h;
        }
    }
}

inline void CameraIspAlgo_3A_IQ_Config(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (!pChData || !ptIspAttr)
        return;

    if ((pChData->nCtrlFlag & 0x20) && !(g_u32IspmidLogFlag & 0x8))
    {
        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);

            if (hIsp)
                DrvIspAwbSwitchHwStatsForHdrPipe(hIsp, 1);
        }
    }

    CameraIspAlgo_3A_StatisticInit(pChData, ptIspAttr);
}

inline void CameraIspAlgo_3A_IQ_LoadApiBin(u32 nDevId, u32 nSerialCh)
{
}

#define ISPMID_CHDBG_INFO(nDev, nCh, eLv, fmt, ...) do { if (CameraCheckChDbgLv(nDev, nCh, eLv)) ISPMID_INFO(fmt, ##__VA_ARGS__); } while (0)
#define ISPMID_CHDBG_DBG(nDev, nCh, eLv, fmt, ...) do { if (CameraCheckChDbgLv(nDev, nCh, eLv)) ISPMID_DBG(fmt, ##__VA_ARGS__); } while (0)

void CameraIspAlgo_DoAe(ISP_DRV_HANDLE isp_drv_handle, IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    AeInfo_t *pAe = &pChData->tAe;
    AeInput_t *ptAeInput = &g_IspAlgoInput[pChData->nDevId].ae;
    static unsigned int bkfps;
    unsigned int nVifCh;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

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
    ptAeInput->hist1_short = NULL;
    ptAeInput->hist2_short = NULL;
    ptAeInput->histIR = ptStats->pRGBIR;
    ptAeInput->tAEDebug = &pAe->tAeDbg;

    if (pChData->nCtrlFlag & 0x10)
    {
        if (!(pChData->nFlagCus3A & 0x2))
        {
            DrvSensorGetFPS(pChData->nSensorID, &ptAeInput->CurFPS);
            DrvDoAe(pAe->hAe, ptAeInput, &pAe->tAeOutput);
            CameraIsp_SensorShutterGainCompensation(nVifCh, pChData);

            if (pAe->tAeOutput.DebandFPS)
            {
                if (pAe->tAeOutput.DebandFPS != ptAeInput->CurFPS)
                {
                    bkfps = ptAeInput->CurFPS;
                    CameraDebugSetSensorFPS(pChData->nSensorID, nVifCh, pAe->tAeOutput.DebandFPS);
                }
            }
            else
            {
                if (bkfps)
                {
                    CameraDebugSetSensorFPS(pChData->nSensorID, nVifCh, bkfps);
                    bkfps = 0;
                }
            }
        }
    }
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
    ptAwbInput = &g_IspAlgoInput[pChData->nDevId].awb;

    ptAwbInput->nSize = sizeof(AwbInput_t);
    ptAwbInput->nBV = pAe->tAeOutput.i4BVx16384;
    ptAwbInput->CurYx10 = pAe->tAeOutput.CurYx10;
    ptAwbInput->CurRgain = pAwb->tAwbOutput.tGain.nRgain;
    ptAwbInput->CurGgain = pAwb->tAwbOutput.tGain.nGrgain;
    ptAwbInput->CurBgain = pAwb->tAwbOutput.tGain.nBgain;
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
            DrvDoAwb(pAwb->hAwb, ptAwbInput, &pAwb->tAwbOutput);
        }
    }
}

void CameraISP_SyncIqDirtyShd(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx)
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
            for (uItemIdx = 0; uItemIdx < E_SHAD_ISP_BLKMAX; uItemIdx++)
            {
                pIqDst->tIqOutput.tIsp.dirtyShd[uItemIdx] |= pIqSrc->tIqOutput.tIsp.dirtyShd[uItemIdx];
            }
        }
    }

    if (eTblIdx & E_CAMERA_UPDATE_IQTBL_ISP_PERFRAME)
    {
        pIqDst = &pChData->tIq[uIqActIdx];
        memset(pIqDst->tIqOutput.tIsp.dirtyShd, 0, sizeof(pIqDst->tIqOutput.tIsp.dirtyShd));
        for (uIqIdx = 0; uIqIdx < uIqBufCnt; uIqIdx++)
        {
            pIqSrc = &pChData->tIq[uIqIdx];
            for (uItemIdx = 0; uItemIdx < E_SHAD_ISP_BLKMAX; uItemIdx++)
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

void CameraISP_UpdateIqDirtyShd(IspMidChData_t *pChData)
{
    IqInfo_t *pIqDst = &pChData->tIq[pChData->ntIq_active_index];

    memcpy(pIqDst->tIqOutput.tIsp.dirtyShd, pIqDst->tIqOutput.tIsp.dirty, sizeof(pIqDst->tIqOutput.tIsp.dirtyShd));
    memcpy(pIqDst->tIqOutput.tMload.dirtyShd, pIqDst->tIqOutput.tMload.dirty, sizeof(pIqDst->tIqOutput.tMload.dirtyShd));
}

void CameraISP_UpdateIqShdPerFrame(IspMidChData_t *pChData)
{
    HalIspRegShadowPerFrame_t *pIqSrc, *pIqDst;

    pIqSrc = &pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.ShdPerFrame;
    pIqDst = &pChData->tIqShdPerFrame[pChData->ntIqPerFrame_active_index];
    memcpy(pIqDst, pIqSrc, sizeof(HalIspRegShadowPerFrame_t));

    {
        DrvMloadShd_t *pIqSrc, *pIqDst;

        pIqSrc = &pChData->tIq[pChData->ntIq_active_index].tIqOutput.tMload;
        pIqDst = &pChData->tIqMloadPerFrame[pChData->ntIqPerFrame_active_index];
        memcpy(pIqDst, pIqSrc, sizeof(DrvMloadShd_t));
    }
}

void CameraISP_UpdateIqTableISP(IqInfo_t *pIqDst, IqInfo_t *pIqSrc)
{
    memcpy(&pIqDst->tIqOutput.tIsp, &pIqSrc->tIqOutput.tIsp, sizeof(DrvIspShd_t));
}

void CameraISP_UpdateIqTableMload(IqInfo_t *pIqDst, IqInfo_t *pIqSrc)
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

void CameraISP_UpdateIqTable(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx)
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

    if (eTblIdx & E_CAMERA_UPDATE_IQTBL_MLOAD)
    {
        CameraISP_UpdateIqTableMload(pIqDst, pIqSrc);
    }
}

void CameraIspAlgo_DoIq(IspMidChData_t *pChData, IspAllStats_t *ptStats, u8 init)
{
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
    ptIqInput = &g_IspAlgoInput[pChData->nDevId].iq;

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
    ptIqInput->nInit = init;
    ptIqInput->nFrameCount = pChData->nFrameCount;
    ptIqInput->nBV = pAe->tAeOutput.i4BVx16384;
    ptIqInput->nGMBlendRatio = pAe->tAeOutput.GMBlendRatio;
    ptIqInput->nTotalGain = (pAe->tAeOutput.SensorGain * pAe->tAeOutput.IspGain + 512) >> 10;
    ptIqInput->nIspGain = pAe->tAeOutput.IspGain;
    ptIqInput->nIspGainHDR = pAe->tAeOutput.IspGainHDR;
    ptIqInput->nShutter = pAe->tAeOutput.Shutter;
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
    ptIqInput->hist1 = ptStats ? ptStats->pHisto0 : NULL;
    ptIqInput->pHdrStats = NULL;

    if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && (pChData->nCtrlFlag & 0x2))
    {
        ptIqInput->nMode = IQ_MODE_YUV;
    }
    else if (IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId))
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

    if (pChData->nCtrlFlag & 0x3)
    {
        DoIq(pIq->hIq, ptIqInput, &pIq->tIqOutput);
    }
}

void CameraIspAlgo_DoIqPerFrame(IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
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
    ptIqInput = &g_IspAlgoInput[pChData->nDevId].iq;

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
    ptIqInput->nShutter = pAe->tAeOutput.Shutter;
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
    ptIqInput->hist1 = ptStats ? ptStats->pHisto0 : NULL;
    ptIqInput->pHdrStats = NULL;

    if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && (pChData->nCtrlFlag & 0x2))
    {
        ptIqInput->nMode = IQ_MODE_YUV;
    }
    else if (IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId))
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

    if (pChData->nCtrlFlag & 0x3)
    {
        DoIqPerFrame(pIq->hIq, ptIqInput, &pIq->tIqOutput);
    }
}

inline void CameraIspAlgo_RefreshIqGainData(IspMidChData_t *pChData)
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
        pIq->tIqOutput.tIsp.Shd.isp_gain_post = 1024;
    }
    else
    {
        if (pIq->tIqOutput.nISPPosition == 1)
        {
            pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = 1024;
            pIq->tIqOutput.tIsp.Shd.isp_gain_post = pAe->tAeOutput.IspGain;
        }
        else
        {
            pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = pAe->tAeOutput.IspGain;
            pIq->tIqOutput.tIsp.Shd.isp_gain_post = 1024;
        }
        pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = 1024;
    }
}

void CameraIspAlgo_UpdateIQ(IspMidChData_t *pChData, IspAllStats_t *ptStats, u32 u32FrameNum)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);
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
        pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAwb = (pChData->bInject3AEn == 1) ? 7 : 4;
    }

    u32CurrentFrameCnt = u32FrameNum % pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal;

    if (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE)
    {
        if ((1 << u32CurrentFrameCnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoIq)
        {
            CameraSwitchToNextIqIndex(pChData);
            CameraISP_UpdateIqTable(pChData, E_CAMERA_UPDATE_IQTBL_ISP | E_CAMERA_UPDATE_IQTBL_MLOAD);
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
        CameraIspAlgo_DoIq(pChData, ptStats, 0);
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

void IspMidWqApplyIqShadow(void *pParam, u32 nIqGroup)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;
    u32 nDevId = ptParam->IspShadowTypeParam_t.nDevId;
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[ptParam->IspShadowTypeParam_t.uCH];

    if (!pChData || !pChData->bChEnabled)
        return;

    if (IspMid_IsDspMode((CameraMode_e)pChData->tIspAttr.eMode))
        _CameraIsp_ApplyIQ(&g_tIspMidHandler[nDevId], ptParam->IspShadowTypeParam_t.uCH, nIqGroup, ptParam->IspShadowTypeParam_t.utIq_index, ptParam->IspShadowTypeParam_t.utIqPerFrame_index);
    else
        _CameraIsp_ApplyIQ(&g_tIspMidHandler[nDevId], ptParam->IspShadowTypeParam_t.uCH, ptParam->IspShadowTypeParam_t.isp_shadow_type, ptParam->IspShadowTypeParam_t.utIq_index, ptParam->IspShadowTypeParam_t.utIqPerFrame_index);
}

IspMidWorkResult_e CameraIsp_AddIqShadowWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, u32 nCameraShadowGroup)
{
    IspMidWorkParam_t tIspMidWorkParam;
    IspMidWorkResult_e eResult = ISPMID_WORK_OK;
    u32 nForceRun;

    tIspMidWorkParam.IspShadowTypeParam_t.nDevId = pChData->nDevId;
    tIspMidWorkParam.IspShadowTypeParam_t.uCH = nSerialCh;
    tIspMidWorkParam.IspShadowTypeParam_t.isp_shadow_type = nCameraShadowGroup;
    tIspMidWorkParam.IspShadowTypeParam_t.utIq_index = pChData->ntIq_active_index;
    tIspMidWorkParam.IspShadowTypeParam_t.utIqPerFrame_index = pChData->ntIqPerFrame_active_index;

    if (nCameraShadowGroup == eCameraIqGroup0_FS)
    {
        nForceRun = (IspMid_GetCtrlMode((CameraMode_e)pChData->tIspAttr.eMode) != E_CTRL_REALTIME_SINGLE) ? 1 : 0;
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG0FS", nForceRun | (u32IspShadowFrmCntDiff << 16));

        if (IspMid_IsDspMode((CameraMode_e)pChData->tIspAttr.eMode) && (IspMid_IsSensorBindExist(pChData->nSensorID) == 1))
        {
            eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A_PHASE2, &tIspMidWorkParam, "IqPhase2", nForceRun | (u32IspShadowFrmCntDiff << 16));
        }
    }

    return eResult;
}

inline int CameraIspApplyLastDgain(u32 nSerialCh, IspMidChData_t *pChData, u32 nIqGroup)
{
    IqInfo_t *pIq;
    u32 u32Gain_P0, u32Gain_P1, u32Gain_Post, u32Gain_P0_Pre;
    ISP_DRV_HANDLE hIsp;
    u32 nGainGroup;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nSerialCh);
        return -1;
    }

    if (pChData->IqNE0.dummy2 == 0xDB)
        return 0;

    pIq = &pChData->tIq[pChData->ntIq_active_index];

    hIsp = DrvIspGetHandle(pChData->nDevId);
    if (!hIsp)
        return -1;

    pChData->nApplyDGainResult = 0;
    pChData->u32ApplyDGainCnt++;

    u32Gain_P0 = pIq->tIqOutput.tIsp.Shd.isp_gain_p0;
    u32Gain_P1 = pIq->tIqOutput.tIsp.Shd.isp_gain_p1;
    u32Gain_Post = pIq->tIqOutput.tIsp.Shd.isp_gain_post;

    if (IspMid_IsPost3DNR(pChData->eRunningMode, pChData->tIspAttr.eHdrType))
    {
        u32Gain_P0_Pre = 0;
    }
    else
    {
        u32Gain_P0_Pre = u32Gain_P0;
        u32Gain_P0 = 0;
    }

    pIq->tIqOutput.tIsp.Shd.wbg.bWbgIsHdrMode = IspMid_IsEnableHdrPipe(pChData->eRunningMode);

    if (IspMid_IsDspMode((CameraMode_e)pChData->tIspAttr.eMode))
        nGainGroup = (nIqGroup >> 3) & 0xA;
    else
        nGainGroup = 0xA;

    ISPMID_CHDBG_INFO(pChData->nDevId, nSerialCh, E_CAMERA_DBG_LV_4, KERN_WARNING "[ApplyLastGain][%d][%d] Dgain = 0x%x\n", pChData->nDevId, nSerialCh, u32Gain_P0);

    DrvIspApplyDGain(hIsp, &pIq->tIqOutput.tIsp.Shd.wbg, u32Gain_P0_Pre, u32Gain_P0, u32Gain_P1, u32Gain_Post, nGainGroup);

    return 0;
}

void IspMidWqApplyDGain(void *pParam, u32 nIqGroup)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;
    void *pTempAddr;
    IqWbgCfg_t *pWBG;
    u32 u32Gain_P0, u32Gain_P1, u32Gain_Post, u32Gain_P0_Pre;
    ISP_DRV_HANDLE hIsp;
    IspMidChData_t *pChData;
    u32 nDevId = ptParam->IspParam_t.nDevId;
    u32 nGainGroup;

    hIsp = DrvIspGetHandle(nDevId);
    if (!hIsp)
        return;

    pChData = g_tIspMidHandler[nDevId].pChData[ptParam->IspParam_t.uCH];
    if (!pChData || !pChData->bChEnabled)
        return;

    pChData->nApplyDGainResult = 0;
    pChData->u32ApplyDGainCnt++;

    pTempAddr = ptParam->IspParam_t.data;
    pWBG = (IqWbgCfg_t *)pTempAddr;
    pTempAddr += sizeof(IqWbgCfg_t);
    u32Gain_P0 = *(u32 *)pTempAddr;
    pTempAddr += sizeof(u32);
    u32Gain_P1 = *(u32 *)pTempAddr;
    pTempAddr += sizeof(u32);
    u32Gain_Post = *(u32 *)pTempAddr;

    if (IspMid_IsPost3DNR(pChData->eRunningMode, pChData->tIspAttr.eHdrType))
    {
        u32Gain_P0_Pre = 0;
    }
    else
    {
        u32Gain_P0_Pre = u32Gain_P0;
        u32Gain_P0 = 0;
    }

    pWBG->bWbgIsHdrMode = IspMid_IsEnableHdrPipe(pChData->eRunningMode);

    if (IspMid_IsDspMode((CameraMode_e)pChData->tIspAttr.eMode))
        nGainGroup = (nIqGroup >> 3) & 0xA;
    else
        nGainGroup = 0xA;

    ISPMID_CHDBG_INFO(nDevId, ptParam->IspParam_t.uCH, E_CAMERA_DBG_LV_4, KERN_WARNING "[ApplyGain][%d][%d] Dgain = 0x%x\n", nDevId, ptParam->IspParam_t.uCH, u32Gain_P0);

    DrvIspApplyDGain(hIsp, pWBG, u32Gain_P0_Pre, u32Gain_P0, u32Gain_P1, u32Gain_Post, nGainGroup);
}

inline IspMidWorkResult_e CameraIsp_AddDGainWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff, u32 nCameraShadowGroup)
{
    IqInfo_t *pIq;
    IspMidWorkParam_t tIspMidWorkParam;
    void *pTempAddr;
    IspMidWorkResult_e eResult;
    u32 nForceRun;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nSerialCh);
        return ISPMID_WORK_FAIL;
    }

    if (pChData->IqNE0.dummy2 == 0xDB)
        return ISPMID_WORK_OK;

    pIq = &pChData->tIq[pChData->ntIq_active_index];

    tIspMidWorkParam.IspParam_t.nDevId = pChData->nDevId;
    tIspMidWorkParam.IspParam_t.uCH = nSerialCh;
    tIspMidWorkParam.IspParam_t.isp_gain_group = nCameraShadowGroup;
    pTempAddr = tIspMidWorkParam.IspParam_t.data;
    memcpy(pTempAddr, &pIq->tIqOutput.tIsp.Shd.wbg, sizeof(IqWbgCfg_t));
    pTempAddr += sizeof(IqWbgCfg_t);
    *(u32 *)pTempAddr = pIq->tIqOutput.tIsp.Shd.isp_gain_p0;
    pTempAddr += sizeof(u32);
    *(u32 *)pTempAddr = pIq->tIqOutput.tIsp.Shd.isp_gain_p1;
    pTempAddr += sizeof(u32);
    *(u32 *)pTempAddr = pIq->tIqOutput.tIsp.Shd.isp_gain_post;

    ISPMID_CHDBG_INFO(pChData->nDevId, nSerialCh, E_CAMERA_DBG_LV_3, KERN_WARNING "[AddGain][%d][%d][%lld + %d] Dgain = 0x%x\n", pChData->nDevId, nSerialCh, uFrameID, u32Dgain_Frm_Cnt_Diff, pIq->tIqOutput.tIsp.Shd.isp_gain_p0);

    nForceRun = (IspMid_GetCtrlMode((CameraMode_e)pChData->tIspAttr.eMode) != E_CTRL_REALTIME_SINGLE) ? 1 : 0;
    uFrameID += u32Dgain_Frm_Cnt_Diff;
    eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID, IspMidWqApplyDGain, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "DGain", nForceRun | (u32Dgain_Frm_Cnt_Diff << 16));

    if (IspMid_IsDspMode((CameraMode_e)pChData->tIspAttr.eMode) && (IspMid_IsSensorBindExist(pChData->nSensorID) == 1) && uFrameID)
    {
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID, IspMidWqApplyDGain, ISPMID_WORK_PARAM_TYPE_3A_PHASE2, &tIspMidWorkParam, "DGainPhase2", nForceRun | (u32Dgain_Frm_Cnt_Diff << 16));
    }

    return eResult;
}

inline void IspMidApplyDGainMode(ISP_DRV_HANDLE hIsp, u16 nDgainMode, u32 nCameraGainGroup)
{
    IqWbgCfg_t tWbg;
    u32 u32Gain_P0, u32Gain_P1, u32Gain_Post, u32Gain_P0_Pre;
    u32 nGainGroup;

    if (!hIsp)
    {
        ISPMID_ERR("%s, NULL handle!\n", __FUNCTION__);
        return;
    }

    memset(&tWbg, 0, sizeof(IqWbgCfg_t));

    if (nDgainMode == 0)
    {
        u32Gain_P0_Pre = 0;
        u32Gain_P0 = 0;
        u32Gain_P1 = 0;
        u32Gain_Post = 0;
    }
    else
    {
        tWbg.r_gain = 1024;
        tWbg.gr_gain = 1024;
        tWbg.gb_gain = 1024;
        tWbg.b_gain = 1024;
        u32Gain_P0_Pre = 1024;
        u32Gain_P0 = 1024;
        u32Gain_P1 = 1024;
        u32Gain_Post = 1024;
    }

    if (nCameraGainGroup == eCameraIqGroup0_FS)
        nGainGroup = 0xA;
    else
        nGainGroup = (nCameraGainGroup >> 3) & 0xA;

    DrvIspApplyDGain(hIsp, &tWbg, u32Gain_P0_Pre, u32Gain_P0, u32Gain_P1, u32Gain_Post, nGainGroup);
}

inline void IspMidWqSetSensorShutter(void *pParam, u32 nIqGroup)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;

    ISPMID_CHDBG_INFO(ptParam->SensorParam_t.nDevId, ptParam->SensorParam_t.nIspCh, E_CAMERA_DBG_LV_9, KERN_WARNING "[ApplyShutter][%d][%d][VifCh:%d] Shutter = 0x%x\n", ptParam->SensorParam_t.nDevId, ptParam->SensorParam_t.nIspCh, ptParam->SensorParam_t.uCH, ptParam->SensorParam_t.uShutter);

    if (!(g_nIspSkipFuncFlag & 0x1))
    {
        DrvSensorSetUs(ptParam->SensorParam_t.uCH, ptParam->SensorParam_t.uShutter);
    }
}

inline void IspMidWqSetSensorGain(void *pParam, u32 nIqGroup)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;

    ISPMID_CHDBG_INFO(ptParam->SensorParam_t.nDevId, ptParam->SensorParam_t.nIspCh, E_CAMERA_DBG_LV_10, KERN_WARNING "[ApplyGain][%d][%d][VifCh:%d] SnrGain = 0x%x\n", ptParam->SensorParam_t.nDevId, ptParam->SensorParam_t.nIspCh, ptParam->SensorParam_t.uCH, ptParam->SensorParam_t.uGain);

    if (!(g_nIspSkipFuncFlag & 0x1))
    {
        DrvSensorSetGain(ptParam->SensorParam_t.uCH, ptParam->SensorParam_t.uGain);
    }
}

IspMidWorkResult_e CameraIsp_AddSensorShutterGainWorkQueue(u32 nIspCh, u32 nVifCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff)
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

    if (!IspMid_IsSensorBindExist(pChData->nSensorID))
    {
        ISPMID_INFO(KERN_WARNING KERN_ERR "%s Snr 0x%x not exist\n", __FUNCTION__, pChData->nSensorID);
        return ISPMID_WORK_FAIL;
    }

    nForceRun = (IspMid_GetCtrlMode((CameraMode_e)pChData->tIspAttr.eMode) != E_CTRL_REALTIME_SINGLE) ? 1 : 0;
    pAe = &pChData->tAe;

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        tIspMidWorkParam.SensorParam_t.nDevId = pChData->nDevId;
        tIspMidWorkParam.SensorParam_t.nIspCh = nIspCh;
        tIspMidWorkParam.SensorParam_t.uCH = nVifCh;
        tIspMidWorkParam.SensorParam_t.uGain = pAe->tAeOutput.SensorGainHDR;
        tIspMidWorkParam.SensorParam_t.uShutter = pAe->tAeOutput.ShutterHDR;
        nResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Shutter_Frm_Cnt_Diff, IspMidWqSetSensorShutter, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, "ShutterS", nForceRun | (u32Shutter_Frm_Cnt_Diff << 16));
        nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Gain_Frm_Cnt_Diff, IspMidWqSetSensorGain, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, "GainS", nForceRun | (u32Gain_Frm_Cnt_Diff << 16));

        ISPMID_CHDBG_INFO(pChData->nDevId, nIspCh, E_CAMERA_DBG_LV_7, KERN_WARNING "[AddShutHdr][%d][%d][VifCh:%d][%lld + %d] Shutter = 0x%x,\n", pChData->nDevId, nIspCh, nVifCh, uFrameID, u32Shutter_Frm_Cnt_Diff, pAe->tAeOutput.ShutterHDR);
        ISPMID_CHDBG_INFO(pChData->nDevId, nIspCh, E_CAMERA_DBG_LV_8, KERN_WARNING "[AddGainHdr][%d][%d][VifCh:%d][%lld + %d] SnrGain = 0x%x,\n", pChData->nDevId, nIspCh, nVifCh, uFrameID, u32Gain_Frm_Cnt_Diff, pAe->tAeOutput.SensorGainHDR);

        nVifCh += CameraIsp_GetVifHdrChOffset();
        strcpy(stShutter, "ShutterL");
        strcpy(stGain, "GainL");
    }

    tIspMidWorkParam.SensorParam_t.nDevId = pChData->nDevId;
    tIspMidWorkParam.SensorParam_t.nIspCh = nIspCh;
    tIspMidWorkParam.SensorParam_t.uCH = nVifCh;
    tIspMidWorkParam.SensorParam_t.uGain = pAe->tAeOutput.SensorGain;
    tIspMidWorkParam.SensorParam_t.uShutter = pAe->tAeOutput.Shutter;
    nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Shutter_Frm_Cnt_Diff, IspMidWqSetSensorShutter, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, stShutter, nForceRun | (u32Shutter_Frm_Cnt_Diff << 16));
    nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Gain_Frm_Cnt_Diff, IspMidWqSetSensorGain, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, stGain, nForceRun | (u32Gain_Frm_Cnt_Diff << 16));

    ISPMID_CHDBG_INFO(pChData->nDevId, nIspCh, E_CAMERA_DBG_LV_7, KERN_WARNING "[AddShut][%d][%d][VifCh:%d][%lld + %d] Shutter = 0x%x\n", pChData->nDevId, nIspCh, nVifCh, uFrameID, u32Shutter_Frm_Cnt_Diff, pAe->tAeOutput.Shutter);
    ISPMID_CHDBG_INFO(pChData->nDevId, nIspCh, E_CAMERA_DBG_LV_8, KERN_WARNING "[AddGain][%d][%d][VifCh:%d][%lld + %d] SnrGain = 0x%x\n", pChData->nDevId, nIspCh, nVifCh, uFrameID, u32Gain_Frm_Cnt_Diff, pAe->tAeOutput.SensorGain);

    return nResult ? ISPMID_WORK_FAIL : ISPMID_WORK_OK;
}

void IspWqIspApplyAeOutputParam(void *pParam, u32 nIqGroup)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;
    IspMidChData_t *pChData;
    AeInfo_t *pAe;

    if (ptParam->AeOutputParam_t.uCH >= ISP_MAX_CHANNEL)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 5589);
        return;
    }

    pChData = g_tIspMidHandler[ptParam->AeOutputParam_t.nDevId].pChData[ptParam->AeOutputParam_t.uCH];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 5596);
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

inline void CameraISP_AddAeOutputParamWorkQueue(u32 nChSerialNum, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff)
{
    IspMidWorkParam_t tIspMidWorkParam;
    AeInfo_t *pAe;

    if (nChSerialNum >= ISP_MAX_CHANNEL)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 5629);
        return;
    }

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 5635);
        return;
    }

    pAe = &pChData->tAe;
    tIspMidWorkParam.AeOutputParam_t.nDevId = pChData->nDevId;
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

    IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspAeOutputParamFrameDiff, IspWqIspApplyAeOutputParam, ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, &tIspMidWorkParam, "AeOutParam", ((IspMid_GetCtrlMode((CameraMode_e)pChData->tIspAttr.eMode) != E_CTRL_REALTIME_SINGLE) ? 1 : 0) | (u32IspAeOutputParamFrameDiff << 16));
}

inline void IspMidWqApplyAeFNx10(void *pParam, u32 nIqGroup)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;

    if (!(g_nIspSkipFuncFlag & 0x1))
    {
        DrvVcmSetAEFN(ptParam->SensorParam_t.uCH, ptParam->SensorParam_t.uFNx10);
    }
}

inline IspMidWorkResult_e CameraIsp_AddAeFNx10WorkQueue(u32 nVifCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32AeFNx10_Frm_Cnt_Diff)
{
    u32 nResult = 0;
    AeInfo_t *pAe;
    IspMidWorkParam_t tIspMidWorkParam;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 5685);
        return ISPMID_WORK_FAIL;
    }

    if (pChData->IqNE0.dummy2 == 0xDB)
        return ISPMID_WORK_OK;

    pAe = &pChData->tAe;
    tIspMidWorkParam.SensorParam_t.uCH = nVifCh;
    tIspMidWorkParam.SensorParam_t.uGain = pAe->tAeOutput.SensorGain;
    tIspMidWorkParam.SensorParam_t.uShutter = pAe->tAeOutput.Shutter;
    tIspMidWorkParam.SensorParam_t.uFNx10 = pAe->tAeOutput.FNx10;
    nResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32AeFNx10_Frm_Cnt_Diff, IspMidWqApplyAeFNx10, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, "AeFNx10", ((IspMid_GetCtrlMode((CameraMode_e)pChData->tIspAttr.eMode) != E_CTRL_REALTIME_SINGLE) ? 1 : 0) | (u32AeFNx10_Frm_Cnt_Diff << 16));

    return nResult ? ISPMID_WORK_FAIL : ISPMID_WORK_OK;
}

inline void CameraIsp_SensorAeNotify(u32 nVifCh, IspMidChData_t *pChData, SensorNotifyType_e eNofityFrameType)
{
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nVifCh);
        return;
    }

    if (g_nIspSkipFuncFlag & 0x1)
        return;

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode) && ((nVifCh % 4) == 0))
    {
        DrvSensorAeNotify(nVifCh, eNofityFrameType);
        nVifCh += CameraIsp_GetVifHdrChOffset();
    }

    DrvSensorAeNotify(nVifCh, eNofityFrameType);
}

void CameraIspAlgo_AWB_SwitchSourceHdrPipe(u32 nSerialCh, IspMidChData_t *pChData)
{
    MS_BOOL bLongFrame;
    ISP_AWB_SOURCE_SELECT_e eIsp_AWB_Source;
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);
    u32 nSensorCurrentFrame;

    if (!pChData || !pChData->bChEnabled || !hIsp)
        return;

    if (!IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        return;

    nSensorCurrentFrame = DrvIspGetSensorFrameCount(pChData->nDevId);
    if (pChData->nSensorLastFrame >= nSensorCurrentFrame)
    {
        pChData->nSensorLastFrame = nSensorCurrentFrame;
        return;
    }
    pChData->nSensorLastFrame = nSensorCurrentFrame;

    eIsp_AWB_Source = (pChData->nFrameCount & 0x2) ? pChData->eAwbSrcSelDefaultSe : pChData->eAwbSrcSelDefaultLe;
    DrvIspAwbStatisticConfigHdr(hIsp, &pChData->tIspAttr, eIsp_AWB_Source);
    bLongFrame = (eIsp_AWB_Source == pChData->eAwbSrcSelDefaultLe) ? 1 : 0;
    DrvIspAwbSwitchHwStatsForHdrPipe(hIsp, bLongFrame);

    {
        ISP_HISTO_SOURCE_SELECT_e eIsp_Histo_Source;

        eIsp_Histo_Source = (pChData->nFrameCount & 0x2) ? E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR : E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR;
        DrvIspHistoStatisticConfigHdr(hIsp, &pChData->tIspAttr, eIsp_Histo_Source, 0);
        bLongFrame = (eIsp_Histo_Source == E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR) ? 1 : 0;
        DrvIspHistoSwitchHwBuffForHdrPipe(hIsp, bLongFrame, 0);
    }
}

void CameraIspAlgo_AWB_SwitchSourceHdrPipeFrameMode(u32 nSerialCh, IspMidChData_t *pChData)
{
    MS_BOOL bLongFrame;
    ISP_AWB_SOURCE_SELECT_e eIsp_AWB_Source_New;
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);

    if (!pChData || !pChData->bChEnabled || !hIsp)
        return;

    if (!IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        return;

    if (pChData->bInject3AEn)
        return;

    eIsp_AWB_Source_New = (pChData->eAwbSrcSel == pChData->eAwbSrcSelDefaultSe) ? pChData->eAwbSrcSelDefaultLe : pChData->eAwbSrcSelDefaultSe;
    DrvIspAwbStatisticConfigHdr(hIsp, &pChData->tIspAttr, eIsp_AWB_Source_New);
    bLongFrame = (eIsp_AWB_Source_New == pChData->eAwbSrcSelDefaultLe) ? 1 : 0;
    DrvIspAwbSwitchHwStatsForHdrPipe(hIsp, bLongFrame);
    pChData->eAwbSrcSel = eIsp_AWB_Source_New;
}

void CameraIspAlgo_Histo_SwitchSourceHdrPipeFrameMode(u32 nSerialCh, IspMidChData_t *pChData)
{
    MS_BOOL bLongFrame;
    ISP_HISTO_SOURCE_SELECT_e eIsp_Histo_Source_New;
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);

    if (!pChData || !pChData->bChEnabled || !hIsp)
        return;

    if (!IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        return;

    eIsp_Histo_Source_New = (pChData->eHistoSrcSel == E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR) ? E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR : E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR;
    DrvIspHistoStatisticConfigHdr(hIsp, &pChData->tIspAttr, eIsp_Histo_Source_New, 0);
    bLongFrame = (eIsp_Histo_Source_New == E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR) ? 1 : 0;
    DrvIspHistoSwitchHwBuffForHdrPipe(hIsp, bLongFrame, 0);
    pChData->eHistoSrcSel = eIsp_Histo_Source_New;
}

void SensorFrameDoneProc(void *pData, void *pParam, void *pVifWdmaId)
{
    IspMidHandle_t *ptIspMidHandler = (IspMidHandle_t *)pData;
    u32 nSensorId = (u32)pParam;
    u32 nWdmaId = (u32)pVifWdmaId;
    unsigned int n;
    IspMidChData_t *pChData;
    u32 nVifCh;

    CamOsMutexLock(&ptIspMidHandler->tGlobalLock);
    ptIspMidHandler->uSensorFrameDoneProcCnt++;

    for (n = 0; n < ISP_MAX_CHANNEL; n++)
    {
        pChData = ptIspMidHandler->pChData[n];
        if (pChData && pChData->bChEnabled && (pChData->nSensorID == nSensorId) && (pChData->nIspChWdmaID == nWdmaId))
        {
            nVifCh = CameraIsp_GetVifChBySensorId(nSensorId, nWdmaId);
            pChData->tDbgInfo.nSensorFrameDoneProcExecCnt++;
            if (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE)
            {
                if (pChData->nCtrlFlag & 0x10)
                {
                    pChData->nCurSensorFID = DrvVifGetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));
                    IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nCurSensorFID, ISPMID_WORK_PARAM_TYPE_SENSOR, 1, 0);
                    CameraIsp_SensorAeNotify(nVifCh, pChData, E_SENSOR_FRAME_ACTIVE);
                    ISPMID_CHDBG_DBG(0, n, E_CAMERA_DBG_LV_11, "[ApplySnr][%d] (%d, %d, %d) ExecFID: [%lld]\n", n, pChData->nSensorID, nVifCh, nWdmaId, pChData->nCurSensorFID);
                }
                break;
            }
        }
    }

    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);
}

void SensorFrameDoneISR(void *pData, void *pDevId)
{
    u32 nVifDevId = (u32)pDevId;
    IspMidHandle_t *ptIspMidHandler;
    int nRet;
    u32 nSensorId = 0, nVifCh = 0, nVifPhy = (u32)pData;
    u8 nGroupID = 0, nDevID, nPlaneID;
    u32 nVifWdmaId;

    g_stIspMidSysInfo.nSensorFrameDoneIsrCnt++;

    if ((nVifDevId >= ISP_DEV_MAX) || (nVifPhy >= 4))
        return;

    DrvVifGetVifChnByPipe(nVifPhy, &nVifCh);
    nDevID = DrvVifChnId2DevId(nVifCh);
    DrvVifDev2GroupId(nDevID, &nGroupID);
    DrvVifGetDev2SnrPadId(nGroupID, nDevID, (u8 *)&nSensorId, &nPlaneID);
    nVifWdmaId = nVifDevId * 16 + nVifPhy;

    if ((nSensorId < 3) && (nVifCh < ISP_WDMA_MAX))
    {
        u32 nIspDevId = 0;
        IspMidThreadWqPool_t *pstWq;

        if (_CameraIspGetIspDeviceMapByWdmaId(nVifWdmaId, &nIspDevId) == -1)
            return;

        ptIspMidHandler = &g_tIspMidHandler[nIspDevId];
        pstWq = &ptIspMidHandler->tSensorWorkQ;
        nRet = IspMidThreadWqAdd(pstWq, SensorFrameDoneProc, ptIspMidHandler, (void *)nSensorId, (void *)nVifWdmaId);
        if (nRet < 0)
        {
            ptIspMidHandler->nAddWqErrCnt++;
            if (ptIspMidHandler->nAddWqErrCnt <= 16)
            {
                ISPMID_ERR("%s, error! nRet=%d, SnrWQ=0x%px, Hand=0x%px, SnrId=%d, WdmaId=%d, VifCh=%d\n", __FUNCTION__, nRet, pstWq, ptIspMidHandler, nSensorId, nVifWdmaId, nVifCh);
                ISPMID_ERR("IspDev[%d] ErrCnt = %d, SnrDoneCnt =%d, ThrdWqNum=%d, ThrdCnt=%d, ThrdFuncCnt=%d, ThrdToutCnt=%d\n", nIspDevId, ptIspMidHandler->nAddWqErrCnt, ptIspMidHandler->uSensorFrameDoneProcCnt,
                           IspMidThreadWqStatusNumWorks(pstWq), IspMidThreadWqStatusWorkCounter(pstWq), IspMidThreadWqStatusFuncCounter(pstWq), IspMidThreadWqStatusTimeoutCounter(pstWq));
            }

            if (nRet == -2)
            {
                IspMidChData_t *pChData;
                unsigned int n;

                for (n = 0; n < ISP_MAX_CHANNEL; n++)
                {
                    pChData = ptIspMidHandler->pChData[n];
                    if (pChData && pChData->bChEnabled && (pChData->nSensorID == nSensorId))
                    {
                        pChData->tDbgInfo.nAddWqErrCnt++;
                        if (pChData->tDbgInfo.nAddWqErrCnt < 5)
                            ISPMID_ERR("IspCh[%d][%d] FULL: ErrCnt = %d, ExecCnt=%d, CurSnrFrmID=%d\n", nIspDevId, n, pChData->tDbgInfo.nAddWqErrCnt, pChData->tDbgInfo.nSensorFrameDoneProcExecCnt, pChData->nCurSensorFID);
                    }
                }
            }
        }
    }
}

inline u64 CameraIspAlgo_AlignNextSensorFID(IspMidChData_t *pChData, u32 u32NextIqFrmCntDiff)
{
    u64 u64NextSensorFID;

    u64NextSensorFID = pChData->nCurSensorFID + 1;

    return u64NextSensorFID;
}

int CameraIspAlgo_IQProcFrame(u32 nCh, IspMidChData_t *pChData, MS_BOOL bCus3AProcFlag, u8 u8Sync3aMode)
{
    u32 u32Cur_Frame_Cnt;
    u64 u64NextSensorFID;
    u32 u32NextIqShadowFrmCntDiff;
    u32 u32SensorExist;
    u8 nVifCh = 0;

    if (pChData->bInject3AEn)
        pChData->nFrameCount++;

    u32Cur_Frame_Cnt = (u32)pChData->nFrameCount % pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal;

    if (pChData->nCtrlFlag & 0x33)
        CameraIspAlgo_UpdateIQ(pChData, &pChData->tRefStatisticsBuf, pChData->nFrameCount);

    u32SensorExist = IspMid_IsSensorBindExist(pChData->nSensorID);
    if (u32SensorExist && !pChData->bInject3AEn)
    {
        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);
        pChData->nCurSensorFID = DrvVifGetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));
        u32NextIqShadowFrmCntDiff = ((pChData->tSrInfo.nAEGainDelay < pChData->tSrInfo.nAEShutterDelay) ? pChData->tSrInfo.nAEShutterDelay : pChData->tSrInfo.nAEGainDelay) + 1;
        pChData->nLast3ASensorFID = pChData->nCurSensorFID;
        u64NextSensorFID = CameraIspAlgo_AlignNextSensorFID(pChData, u32NextIqShadowFrmCntDiff);
    }
    else
    {
        pChData->nCurSensorFID = 0;
        u32NextIqShadowFrmCntDiff = pChData->bInject3AEn ? 0 : 1;
        u64NextSensorFID = pChData->nFrameCount;
        pChData->nLast3ASensorFID = 0;
    }

    if ((bCus3AProcFlag || ((1 << u32Cur_Frame_Cnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe)) && ((pChData->nCtrlFlag & 0x10) || u8Sync3aMode) && pChData->tAe.tAeOutput.Change && !pChData->bInject3AEn)
    {
        if (u32SensorExist)
        {
            if (CameraIsp_AddSensorShutterGainWorkQueue(nCh, nVifCh, pChData, u64NextSensorFID, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff) == ISPMID_WORK_FAIL)
            {
                pChData->tDbgInfo.nAddWqErrCnt++;
                if (pChData->tDbgInfo.nAddWqErrCnt < 20)
                {
                    ISPMID_ERR("[%d][%d]Add ShutterGain WQ fail, Add[%lld + %d], Execute[%lld]\n", pChData->nDevId, nCh, u64NextSensorFID, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->nCurSensorFID);
                    ISPMID_ERR("ErrCnt = %d, SnrIsrCnt = %d, SnrFDProcCnt =%d, ExecCnt = %d\n", pChData->tDbgInfo.nAddWqErrCnt, g_stIspMidSysInfo.nSensorFrameDoneIsrCnt, g_tIspMidHandler[pChData->nDevId].uSensorFrameDoneProcCnt, pChData->tDbgInfo.nSensorFrameDoneProcExecCnt);
                }
            }

            if (CameraIsp_AddAeFNx10WorkQueue(nVifCh, pChData, u64NextSensorFID, pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff) == ISPMID_WORK_FAIL)
            {
                ISPMID_DBG("[%d]Add AeFNx10 WQ fail, Add[%lld + %d], Execute[%lld]\n", nCh, u64NextSensorFID, pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff, pChData->nCurSensorFID);
            }
        }
    }

    if (pChData->nCtrlFlag & 0x30)
    {
        if (CameraIsp_AddDGainWorkQueue(nCh, pChData, u64NextSensorFID, u32NextIqShadowFrmCntDiff, eCameraIqGroup0_FS) == ISPMID_WORK_FAIL)
        {
            pChData->tDbgInfo.nAddWqErrCnt++;
            if (pChData->tDbgInfo.nAddWqErrCnt < 20)
                ISPMID_ERR("[%d][%d]Add DGain WQ fail, ErrCnt = %d, Add[%lld + %d], Execute[%lld]\n", pChData->nDevId, nCh, pChData->tDbgInfo.nAddWqErrCnt, u64NextSensorFID, u32NextIqShadowFrmCntDiff, pChData->u64CtxProcFrameID);
        }
    }

    if ((pChData->nCtrlFlag & 0x3) && (pChData->IqNE0.dummy2 != 0xDB))
    {
        if (CameraIsp_AddIqShadowWorkQueue(nCh, pChData, u64NextSensorFID, u32NextIqShadowFrmCntDiff, eCameraIqGroup0_FS) == ISPMID_WORK_FAIL)
        {
            pChData->tDbgInfo.nAddWqErrCnt++;
            if (pChData->tDbgInfo.nAddWqErrCnt < 20)
            {
                ISPMID_ERR("[%d][%d]Add IQG0FS WQ fail, ErrCnt = %d, Add[%lld + %d], Execute[%lld]\n", pChData->nDevId, nCh, pChData->tDbgInfo.nAddWqErrCnt, u64NextSensorFID, u32NextIqShadowFrmCntDiff, pChData->u64CtxProcFrameID);
                ISPMID_ERR("[C0]Rdma=%d, FD=%d, [C1]Rdma=%d, FD=%d\n", DrvIspGetRdmaFenceID(DrvIspGetHandle(pChData->nDevId), E_ISP_DMA_PIPE0), (u16)g_tIspMidHandler[pChData->nDevId].nFDLastRdmaFenceID[0],
                           DrvIspGetDebugFenceID(DrvIspGetHandle(pChData->nDevId), 5), (u16)g_tIspMidHandler[pChData->nDevId].nFDLastRdmaFenceID[1]);
            }
            else if (pChData->tDbgInfo.nAddWqErrCnt < 25)
            {
                ISPMID_ERR("===== [%d][%d] AddWqErrCnt = %d, Dump all queue buffer =====\n", pChData->nDevId, nCh, pChData->tDbgInfo.nAddWqErrCnt);
                IspMidWorkDumpQueue(&pChData->tIspMidWorkQ);
                ISPMID_ERR("===== [%d][%d] ===== Dump all queue buffer End ==========\n", pChData->nDevId, nCh);
            }
        }

        ISPMID_CHDBG_DBG(pChData->nDevId, nCh, E_CAMERA_DBG_LV_1, "[AddWQ][%d][%d] FID[%lld + %d], IQ(%d, %d)\n", pChData->nDevId, nCh, u64NextSensorFID, u32NextIqShadowFrmCntDiff, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
    }

    if ((bCus3AProcFlag || ((1 << u32Cur_Frame_Cnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe)) && ((pChData->nCtrlFlag & 0x10) || u8Sync3aMode))
    {
        CameraISP_AddAeOutputParamWorkQueue(nCh, pChData, pChData->bInject3AEn ? (u32)pChData->nFrameCount : (u32)(pChData->nFrameCount + 1), 0);
    }

    return 0;
}

void FrameDoneProcFrameMode(u32 nDevId, IspMidChData_t *pChData, long unsigned int nParam)
{
    ProcFrameInfo_t tFrameInfo;
    ISP_DRV_HANDLE hIsp;
    u32 u32Do3aEnable = 0;
    int nFenceDiff;

    hIsp = DrvIspGetHandle(nDevId);
    if (!hIsp)
    {
        ISPMID_ERR("%s, line:%d\n", __FUNCTION__, 6537);
        return;
    }

    g_tIspMidHandler[nDevId].nFrameDoneProcFrameModeCounter[0]++;

    nFenceDiff = (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0] - DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0);
    if ((nFenceDiff >= 0) && (nFenceDiff < 32))
        return;

    while (1)
    {
        u32 nFrameSerialCh;
        u8 nVifCh;
        IspMidChData_t *pFrameChData;
        u32 u32SensorExist;
        u64 nNearestFrameID, nMinmumFrameID;
        IspMidWorkResult_e eResult;
        u32 nProc3ADev, nProc3ACh;

        if (IspFrameCtxtRingBufPop(g_tIspMidHandler[nDevId].hProcFrameQueue[0], &tFrameInfo) < 0)
            return;

        nFrameSerialCh = tFrameInfo.nCh;
        nProc3ADev = nDevId;
        nProc3ACh = nFrameSerialCh;
        pFrameChData = g_tIspMidHandler[nDevId].pChData[nFrameSerialCh];
        g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0] = tFrameInfo.nFenceID;

        if (!pFrameChData || !pFrameChData->bChEnabled || (pFrameChData->nReOpenedFenceId != tFrameInfo.nReOpenedFenceId))
        {
            ISPMID_INFO(KERN_WARNING "[%d][%d] Skip CtxRingPool frame, ReOpenedFenceId = (%d, %d), \n", nDevId, nFrameSerialCh, pFrameChData->nReOpenedFenceId, tFrameInfo.nReOpenedFenceId);
            ISPMID_INFO(KERN_WARNING "[%d][VPE_CMDQ_ID_0] LastFenceId= (%d, %d)\n", nDevId, (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0], DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0));

            if (DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0) <= (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0])
                break;
            continue;
        }

        u32SensorExist = IspMid_IsSensorBindExist(pFrameChData->nSensorID);
        if (u32SensorExist)
            nVifCh = CameraIsp_GetVifChBySensorId(pFrameChData->nSensorID, pFrameChData->nIspChWdmaID);

        if ((pFrameChData->nCtrlFlag & 0xC) && (pFrameChData->IqNE0.dummy2 != 0xDB))
        {
            if (tFrameInfo.nMloadBufID >= 0)
                IspMLoadFreeFrame(pFrameChData->hMload, tFrameInfo.nMloadBufID);
        }

        pFrameChData->u32FrameEndTime = CameraGetCurTime(CAM_OS_TIME_DIFF_MS);
        pFrameChData->u32SwProcTime = (pFrameChData->u32FrameEndTime > pFrameChData->u32CurTime) ? (pFrameChData->u32FrameEndTime - pFrameChData->u32CurTime) : 0;
        pFrameChData->u32RdmaFenceId = tFrameInfo.nFenceID;
        pFrameChData->u64FDProcFrameID = tFrameInfo.nFrameID;
        pFrameChData->u32HwProcTime = nParam >> 20;

        if (tFrameInfo.nFrameID > pFrameChData->u64CtxProcFrameID)
        {
            ISPMID_INFO(KERN_WARNING "\n[ds]Ch=%d, FrameInfo.FrameId=%lld, u32CtxProcFrameId=%lld", tFrameInfo.nCh, tFrameInfo.nFrameID, pFrameChData->u64CtxProcFrameID);
        }
        else if (tFrameInfo.hStatisBuf)
        {
            if (!pFrameChData->bInject3AEn)
                pFrameChData->nFrameCount++;

            if (tFrameInfo.bBypass3AProc == 1)
            {
                ISPMID_INFO(KERN_WARNING "[%d] Bypass 3A/IQ process\n", nFrameSerialCh);
            }
            else
            {
                if (tFrameInfo.tStatsBufInfo.pAE0)
                {
                    pFrameChData->tRefStatisticsBuf = tFrameInfo.tStatsBufInfo;

                    if (IspMid_IsEnableHdrPipe(pFrameChData->eRunningMode) == 1)
                    {
                        if (pFrameChData->pAwbBackup && pFrameChData->pAwbShortFrameBackup)
                        {
                            if (tFrameInfo.eAwbSrcSel == pFrameChData->eAwbSrcSelDefaultLe)
                                pFrameChData->tRefStatisticsBuf.pAWB_short_frame = pFrameChData->pAwbShortFrameBackup;
                            else
                                pFrameChData->tRefStatisticsBuf.pAWB = pFrameChData->pAwbBackup;
                        }
                        pFrameChData->pAwbBackup = pFrameChData->tRefStatisticsBuf.pAWB;
                        pFrameChData->pAwbShortFrameBackup = pFrameChData->tRefStatisticsBuf.pAWB_short_frame;

                        if (pFrameChData->pHisto0Backup && pFrameChData->pHisto0ShortFrameBackup)
                        {
                            if (tFrameInfo.eHistoSrcSel == E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR)
                                pFrameChData->tRefStatisticsBuf.pHisto0_Short_Frame = pFrameChData->pHisto0ShortFrameBackup;
                            else
                                pFrameChData->tRefStatisticsBuf.pHisto0 = pFrameChData->pHisto0Backup;
                        }
                        pFrameChData->pHisto0Backup = pFrameChData->tRefStatisticsBuf.pHisto0;
                        pFrameChData->pHisto0ShortFrameBackup = pFrameChData->tRefStatisticsBuf.pHisto0_Short_Frame;
                    }

                    g_tIspMidHandler[nDevId].tMemAlloc.flush_cache(tFrameInfo.tStatsBufInfo.pAE0, DrvIspGetHwStatisticsBufferSize());
                }

                pFrameChData->tDbgInfo.nCount++;

                DrvIspHdrReadDynamicAlign(hIsp, 0, pFrameChData->IqHDR.nalignGain);

                if ((pFrameChData->nCtrlFlag & 0x1) && pFrameChData->tRefStatisticsBuf.pNE)
                    DrvIspDnrReadIqNoiseEst(hIsp, 0, (u16 *)&pFrameChData->IqNE0, pFrameChData->tRefStatisticsBuf.pNE);

                if (pFrameChData->nCtrlFlag & 0x10)
                {
                    nNearestFrameID = pFrameChData->nFrameCount;
                    nMinmumFrameID = (nNearestFrameID > 16) ? (nNearestFrameID - 16) : 1;
                    while (nNearestFrameID)
                    {
                        eResult = IspMidWorkExecute(&pFrameChData->tIspMidWorkQ, nNearestFrameID, ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, 1, 0);
                        if (eResult == ISPMID_WORK_OK)
                            break;

                        nNearestFrameID--;
                        if (nNearestFrameID < nMinmumFrameID)
                            break;
                    }
                }

                pFrameChData->nCurSensorFID = DrvVifGetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pFrameChData));

                if (!(g_nIspSkipFuncFlag & 0x2))
                {
                    if (pFrameChData->nCurSensorFID != pFrameChData->nLast3ASensorFID)
                        u32Do3aEnable = 1;
                    else if (pFrameChData->nCurSensorFID == 0)
                        u32Do3aEnable = 1;

                    if ((pFrameChData->nCtrlFlag & 0x70) && (pFrameChData->nFlagCus3A & 0x1A) && !pFrameChData->bInject3AEn)
                        CameraIsp_TriggerFrameEvent(nProc3ADev, nProc3ACh, 0);

                    if (u32Do3aEnable && !(pFrameChData->nFlagCus3A & 0x2))
                        CameraIspAlgo_IQProcFrame(nFrameSerialCh, pFrameChData, 0, 0);
                }
            }
        }

        if (pFrameChData->hHwStatisticsBufPoolHandler && tFrameInfo.hStatisBuf)
        {
            if (BufPoolPut(pFrameChData->hHwStatisticsBufPoolHandler, tFrameInfo.hStatisBuf) == 0)
                pFrameChData->tDbgInfo.nStatistBufPutCnt++;
        }

        nFenceDiff = (u16)pFrameChData->u32RdmaFenceId - DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0);
        if ((nFenceDiff >= 0) && (nFenceDiff < 32))
            break;
    }
}

int CameraIspAlgo_SetAeParamRealtime(u32 nCh, IspMidChData_t *pChData)
{
    unsigned int nVifCh;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    if (!IspMid_IsSensorBindExist(pChData->nSensorID))
        return -1;

    if (pChData->tAe.tAeOutput.Change && (pChData->nCtrlFlag & 0x10))
        CameraIsp_AddSensorShutterGainWorkQueue(nCh, nVifCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff);

    CameraIsp_AddAeFNx10WorkQueue(nVifCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff);

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) && (pChData->nCtrlFlag & 0x10))
    {
        IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 1, 0);
        CameraIsp_SensorAeNotify(nVifCh, pChData, E_SENSOR_FRAME_ACTIVE);
        ISPMID_CHDBG_DBG(pChData->nDevId, nCh, E_CAMERA_DBG_LV_11, "[ApplySnr][Ch%d] VifCh=%d, FCnt=%lld\n", nCh, nVifCh, pChData->nFrameCount);
    }

    return 0;
}

int CameraIspAlgo_IQProcRealtime(u32 nCh, IspMidChData_t *pChData)
{
    u32 u32CurrentFrameCnt = (u32)pChData->nFrameCount % pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal;

    if (pChData->nCtrlFlag & 0x33)
        CameraIspAlgo_UpdateIQ(pChData, &pChData->tRefStatisticsBuf, pChData->nFrameCount);

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
    {
        u32 u32SensorExist = IspMid_IsSensorBindExist(pChData->nSensorID);

        if (u32SensorExist)
            pChData->nCurSensorFID = DrvVifGetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));
        else
            pChData->nCurSensorFID = 0;

        pChData->nLast3ASensorFID = pChData->nCurSensorFID;
    }

    if (((1 << u32CurrentFrameCnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe) && !(pChData->nFlagCus3A & 0x2))
    {
        if (pChData->tAe.tAeOutput.Change && (pChData->nCtrlFlag & 0x10))
        {
            unsigned int nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

            CameraIsp_AddSensorShutterGainWorkQueue(nCh, nVifCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff);
            CameraIsp_AddAeFNx10WorkQueue(nVifCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uAeFNx10FrmCntDiff);
        }
    }

    if (pChData->nCtrlFlag & 0x30)
        CameraIsp_AddDGainWorkQueue(nCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uIspGainFrmCntDiff, 1);

    if ((pChData->nCtrlFlag & 0x3) && (pChData->IqNE0.dummy2 != 0xDB))
    {
        CameraIsp_AddIqShadowWorkQueue(nCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uApplyIQFrmCntDiff, 1);
        ISPMID_CHDBG_INFO(pChData->nDevId, nCh, E_CAMERA_DBG_LV_1, KERN_WARNING "[AddIQ][%d][%d] FID[%lld + %d], IQ(%d, %d)\n", pChData->nDevId, nCh, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uApplyIQFrmCntDiff, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
    }

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI) && ((1 << u32CurrentFrameCnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe))
    {
        if (pChData->nCtrlFlag & 0x10)
            CameraISP_AddAeOutputParamWorkQueue(nCh, pChData, pChData->nFrameCount + 1, 0);
    }

    return 0;
}

void FrameDoneProcRealTimeMultiCamMode(u32 nDevId, IspMidChData_t *pChData, long unsigned int nParam)
{
    ProcFrameInfo_t tFrameInfo;
    ISP_DRV_HANDLE hIsp;
    int nFenceDiff;

    hIsp = DrvIspGetHandle(nDevId);
    if (!hIsp)
    {
        ISPMID_ERR("%s, line:%d\n", __FUNCTION__, 7047);
        return;
    }

    g_tIspMidHandler[nDevId].nFrameDoneProcFrameModeCounter[0]++;

    nFenceDiff = (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0] - DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0);
    if ((nFenceDiff >= 0) && (nFenceDiff < 32))
        return;

    while (1)
    {
        u32 nFrameSerialCh;
        IspMidChData_t *pFrameChData;
        u64 nNearestFrameID, nMinmumFrameID;
        IspMidWorkResult_e eResult;
        u32 nProc3ADev, nProc3ACh;

        if (IspFrameCtxtRingBufPop(g_tIspMidHandler[nDevId].hProcFrameQueue[0], &tFrameInfo) < 0)
            return;

        nFrameSerialCh = tFrameInfo.nCh;
        nProc3ADev = nDevId;
        nProc3ACh = nFrameSerialCh;
        pFrameChData = g_tIspMidHandler[nDevId].pChData[nFrameSerialCh];
        g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0] = tFrameInfo.nFenceID;

        if (!pFrameChData || !pFrameChData->bChEnabled)
        {
            ISPMID_INFO(KERN_WARNING "[%d][VPE_CMDQ_ID_0] LastFenceId= (%d, %d)\n", nDevId, (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0], DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0));

            if (DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0) <= (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0])
                break;
            continue;
        }

        if (pFrameChData->nReOpenedFenceId != tFrameInfo.nReOpenedFenceId)
        {
            ISPMID_INFO(KERN_WARNING "[FD Reopen skip][Dev%d] RDMA Fence(ctx/riu/pop): (%u/%u/%u)\n", nDevId, (u16)g_tIspMidHandler[nDevId].nRdmaFenceID[0], DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0), (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0]);
            ISPMID_INFO(KERN_WARNING "[FD Reopen skip][Ch%d] ReOpenedFenceId = (%d, %d)\n", nFrameSerialCh, pFrameChData->nReOpenedFenceId, tFrameInfo.nReOpenedFenceId);

            if (DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0) <= (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0])
                break;
            continue;
        }

        if ((pFrameChData->nCtrlFlag & 0xC) && (pFrameChData->IqNE0.dummy2 != 0xDB))
        {
            if (tFrameInfo.nMloadBufID >= 0)
                IspMLoadFreeFrame(pFrameChData->hMload, tFrameInfo.nMloadBufID);
        }

        pFrameChData->u32FrameEndTime = CameraGetCurTime(CAM_OS_TIME_DIFF_MS);
        pFrameChData->u32SwProcTime = (pFrameChData->u32FrameEndTime > pFrameChData->u32CurTime) ? (pFrameChData->u32FrameEndTime - pFrameChData->u32CurTime) : 0;
        pFrameChData->u32RdmaFenceId = tFrameInfo.nFenceID;
        pFrameChData->u32HwProcTime = nParam >> 20;
        pFrameChData->u64FDProcFrameID = tFrameInfo.nFrameID;

        if (DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0) != (u16)pFrameChData->u32RdmaFenceId)
            tFrameInfo.bBypass3AProc = 1;

        if (tFrameInfo.nFrameID > pFrameChData->u64CtxProcFrameID)
        {
            ISPMID_INFO(KERN_WARNING "\n[ds]Ch=%d, FrameInfo.FrameId=%lld, u32CtxProcFrameId=%lld", tFrameInfo.nCh, tFrameInfo.nFrameID, pFrameChData->u64CtxProcFrameID);
        }
        else if (tFrameInfo.hStatisBuf)
        {
            if (tFrameInfo.bBypass3AProc == 1)
            {
                ISPMID_INFO(KERN_WARNING "[%d] Bypass 3A/IQ process\n", nFrameSerialCh);
            }
            else
            {
                pFrameChData->nFrameCount++;

                if (tFrameInfo.tStatsBufInfo.pAE0)
                    pFrameChData->tRefStatisticsBuf = tFrameInfo.tStatsBufInfo;

                pFrameChData->tDbgInfo.nCount++;

                if ((pFrameChData->nCtrlFlag & 0x1) && pFrameChData->tRefStatisticsBuf.pNE)
                    DrvIspDnrReadIqNoiseEst(hIsp, 0, (u16 *)&pFrameChData->IqNE0, pFrameChData->tRefStatisticsBuf.pNE);

                if (pFrameChData->nCtrlFlag & 0x10)
                {
                    nNearestFrameID = pFrameChData->nFrameCount;
                    nMinmumFrameID = (nNearestFrameID > 16) ? (nNearestFrameID - 16) : 1;
                    while (nNearestFrameID)
                    {
                        eResult = IspMidWorkExecute(&pFrameChData->tIspMidWorkQ, nNearestFrameID, ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, 1, 0);
                        if (eResult == ISPMID_WORK_OK)
                            break;

                        nNearestFrameID--;
                        if (nNearestFrameID < nMinmumFrameID)
                            break;
                    }
                }

                if (!(g_nIspSkipFuncFlag & 0x2))
                {
                    if ((pFrameChData->nCtrlFlag & 0x70) && (pFrameChData->nFlagCus3A & 0x1A) && !pFrameChData->bInject3AEn)
                        CameraIsp_TriggerFrameEvent(nProc3ADev, nProc3ACh, 0);
                }
            }
        }

        if (pFrameChData->hHwStatisticsBufPoolHandler && tFrameInfo.hStatisBuf)
        {
            if (BufPoolPut(pFrameChData->hHwStatisticsBufPoolHandler, tFrameInfo.hStatisBuf) == 0)
                pFrameChData->tDbgInfo.nStatistBufPutCnt++;
        }

        nFenceDiff = (u16)pFrameChData->u32RdmaFenceId - DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0);
        if ((nFenceDiff >= 0) && (nFenceDiff < 32))
            break;
    }
}

void FrameDoneProcRealTimeMode(u32 nDevId, IspMidChData_t *pChData, u32 nSerialCh)
{
    ISP_DRV_HANDLE hIsp;

    if (IspLogGetEn() & 0x4)
        IspLogPrintTimeStamp("FE_P+");

    hIsp = DrvIspGetHandle(nDevId);
    if (!hIsp)
    {
        ISPMID_ERR("%s, NULL handle!\n", __FUNCTION__);
        return;
    }

    if (IspmidLogFlagEnabled(0x20000))
    {
        if (((u32)pChData->nFrameCount == ((g_u32Ispmid1stFrames == (u32)-1) ? 1 : (g_u32Ispmid1stFrames - 1))) && pChData->n3DnrLevel)
            DrvIspResetIp(hIsp, 1);
    }

    if (pChData->hHwStatisticsBufPoolHandler && pChData->tHwStatisticsBufPoolInfo.pVirt)
    {
        DrvIspAssignStatisticsBufInfo(hIsp, BufGetVirtAddr(pChData->hHwStatisticsBufHandler), &pChData->tRefStatisticsBuf);
        g_tIspMidHandler[nDevId].tMemAlloc.flush_cache(BufGetVirtAddr(pChData->hHwStatisticsBufHandler), BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler));

        if (!pChData->bDropIspCmdqFrameEnable)
        {
            BufPoolPut(pChData->hHwStatisticsBufPoolHandler, pChData->hHwStatisticsBufHandler);
            pChData->hHwStatisticsBufHandler = pChData->hRefStatisticsBufHandler;
            pChData->hRefStatisticsBufHandler = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);
        }
        pChData->bDropIspCmdqFrameEnable = 0;
    }

    pChData->nFrameCount++;
    pChData->tDbgInfo.nCount++;

    if (IspLogGetEn() & 0x4)
        IspLogPrintTimeStamp("FE_P-");
}

static void *tIspMidHandleMap[1];

inline u32 CameraGetDevIdByIspMidHandle(IspMidHandle_t *ptIspMidHandler)
{
    u32 i;

    for (i = 0; i < ISP_DEV_MAX; i++)
    {
        if (tIspMidHandleMap[i] == ptIspMidHandler)
            return i;
    }

    return 0;
}

void FrameDoneProc(void *pData, void *pParam)
{
    IspMidHandle_t *ptIspMidHandler = (IspMidHandle_t *)pData;
    IspMidChData_t *pChData;
    u32 nSerialCh;
    u32 nDevId = CameraGetDevIdByIspMidHandle(ptIspMidHandler);

    CamOsMutexLock(&ptIspMidHandler->tGlobalLock);
    nSerialCh = ptIspMidHandler->nCurSerialCh;

    if (nSerialCh < ISP_MAX_CHANNEL)
    {
        pChData = ptIspMidHandler->pChData[nSerialCh];
        if (!pChData)
        {
            ISPMID_ERR("[%s] pChData is NULL: %d\n", __FUNCTION__, nSerialCh);
        }
        else if (pChData->bChEnabled)
        {
            switch (IspMid_GetCtrlMode(pChData->eRunningMode))
            {
                case E_CTRL_FRAME:
                    FrameDoneProcFrameMode(nDevId, pChData, (unsigned long)pParam);
                    break;
                case E_CTRL_REALTIME_MULTI:
                    FrameDoneProcRealTimeMultiCamMode(nDevId, pChData, (unsigned long)pParam);
                    break;
                default:
                    if (!(g_nIspSkipFuncFlag & 0x2))
                        FrameDoneProcRealTimeMode(nDevId, pChData, nSerialCh);
                    break;
            }
        }
    }

    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);
}

void FrameStartProc(void *pData, void *pParam)
{
    IspMidHandle_t *ptIspMidHandler = (IspMidHandle_t *)pData;
    IspMidChData_t *pChData;
    ISP_DRV_HANDLE hIsp;
    unsigned int nVifCh;
    u32 nSerialCh;
    MS_BOOL bSkipFrameEn = 0;
    IspMidWorkResult_e eRetValSensor, eRetVal3A;
    u32 nDevId = CameraGetDevIdByIspMidHandle(ptIspMidHandler);
    u32 nCurChDataOpenedCounter;

    CamOsMutexLock(&ptIspMidHandler->tGlobalLock);
    nSerialCh = ptIspMidHandler->nCurSerialCh;
    if (nSerialCh >= ISP_MAX_CHANNEL)
        goto FrameStartProc_End;

    hIsp = DrvIspGetHandle(nDevId);
    pChData = ptIspMidHandler->pChData[nSerialCh];
    if (!pChData || !hIsp)
    {
        ISPMID_ERR("[%s] pChData is NULL: %d\n", __FUNCTION__, nSerialCh);
        goto FrameStartProc_End;
    }

    if (!pChData->bChEnabled)
        goto FrameStartProc_End;

    switch (IspMid_GetCtrlMode(pChData->eRunningMode))
    {
        case E_CTRL_FRAME:
            goto FrameStartProc_End;

        case E_CTRL_REALTIME_MULTI:
        {
            IspMidChData_t *pPreChData;
            u32 nPreIspCh, nPreVifCh;

            nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter(nDevId);
            nPreIspCh = CameraIsp_GetIspChByAfifoId(nDevId, &ptIspMidHandler->nCurAfifoId, nCurChDataOpenedCounter);
            pPreChData = ptIspMidHandler->pChData[nPreIspCh];
            nPreVifCh = CameraIsp_GetVifChBySensorId(pPreChData->nSensorID, pPreChData->nIspChWdmaID);

            if (pPreChData->nCtrlFlag & 0x10)
            {
                eRetValSensor = IspMidWorkExecute(&pPreChData->tIspMidWorkQ, pPreChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 1, 0);
                CameraIsp_SensorAeNotify(nPreVifCh, pPreChData, E_SENSOR_FRAME_ACTIVE);
                ISPMID_CHDBG_DBG(nDevId, nPreIspCh, E_CAMERA_DBG_LV_11, "[ApplySnrInFS][Ch%d] VifCh=%d, FCnt=%lld\n", nPreIspCh, nPreVifCh, pPreChData->nFrameCount);
            }

            ptIspMidHandler->nCurAfifoId = CameraIsp_GetNextAfifoId(hIsp, nCurChDataOpenedCounter, ptIspMidHandler->nCurAfifoId);
            nSerialCh = CameraIsp_GetIspChByAfifoId(nDevId, &ptIspMidHandler->nCurAfifoId, nCurChDataOpenedCounter);
            pChData = ptIspMidHandler->pChData[nSerialCh];
            break;
        }

        default:
            break;
    }

    if (IspLogGetEn() & 0x4)
        IspLogPrintTimeStamp("FS_P+");

    if ((pChData->nFrameCount >= 3) && (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE))
    {
        if ((pChData->nCtrlFlag & 0x70) && (pChData->nFlagCus3A & 0x1A))
            CameraIsp_TriggerFrameEvent(pChData->nDevId, nSerialCh, 0);
    }

    bSkipFrameEn = (g_nIspSkipFuncFlag & 0x2) ? 1 : 0;
    if (bSkipFrameEn)
        goto FrameStartProc_End;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    if (ptIspMidHandler->nCmdQBufMode && g_tIspMidHandler[nDevId].pLocalMhalCmdQ)
    {
        u16 u16CurFence;
        static unsigned int nsCheckCmdQTimeOutCounter = 0;

        u16CurFence = DrvIspGetDebugFenceID(hIsp, 2);
        if (u16CurFence < gu16CmdIspIdleFenceId[nDevId])
        {
            ISPMID_DBG("[Skip IQ][Ch%d]: (%u , %u), Fcnt = %d, TimeOutCnt = %d\n", nSerialCh, gu16CmdIspIdleFenceId[nDevId], u16CurFence, pChData->nFrameCount, nsCheckCmdQTimeOutCounter);

            if (nsCheckCmdQTimeOutCounter < 300)
            {
                nsCheckCmdQTimeOutCounter++;
            }
            else
            {
                nsCheckCmdQTimeOutCounter = 0;
                gu16CmdIspIdleFenceId[nDevId] = u16CurFence;
                CameraIspCmdqBuffer_CleanCmdq(pChData, CameraIsp_ChDataOpenedCounter(nDevId));
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
                CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, CameraIsp_VifCh2IspPipe(pChData), 0);
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }

            pChData->bDropIspCmdqFrameEnable = 1;
            pChData->nDropIspCmdqFrameCnt++;
            goto FrameStartProc_End;
        }
        else
        {
            nsCheckCmdQTimeOutCounter = 0;
        }
    }

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
    {
        if (ptIspMidHandler->nCmdQBufMode)
        {
            if (CameraIspCmdqBuffer_GetNextWrBufPtr(pChData) == -1)
            {
                ISPMID_ERR("[%s][%d][%d] Isp cmdq get next write buffer pointer failed\n", __FUNCTION__, nDevId, nSerialCh);
                goto FrameStartProc_End;
            }

            CameraContextSwitchIspPipeActive(nSerialCh, pChData, pChData->nFrameCount);
            CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, CameraIsp_VifCh2IspPipe(pChData), 0);
            CameraIspCmdqBuffer_FinishBufferWrite(pChData);
        }
        goto FrameStartProc_End;
    }

    if (ptIspMidHandler->nCmdQBufMode)
    {
        if (CameraIspCmdqBuffer_GetNextWrBufPtr(pChData) == -1)
        {
            pChData->bDropIspCmdqFrameEnable = 1;
            pChData->nDropIspCmdqFrameCnt++;
            goto FrameStartProc_End;
        }

        CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, CameraIsp_VifCh2IspPipe(pChData), 1);
    }

    if (pChData->hHwStatisticsBufPoolHandler && pChData->hHwStatisticsBufHandler && pChData->hRefStatisticsBufHandler)
    {
        DrvIspAssignHwStatisticsBuffer(hIsp, BufGetMiuAddr(pChData->hRefStatisticsBufHandler), BufGetVirtAddr(pChData->hRefStatisticsBufHandler), BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler), 1);
        g_tIspMidHandler[nDevId].tMemAlloc.flush_cache(BufGetVirtAddr(pChData->hRefStatisticsBufHandler), DrvIspGetHwStatisticsBufferSize());
    }

    if (pChData->nCtrlFlag & 0x10)
    {
        eRetValSensor = IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 0, 0);
        CameraIsp_SensorAeNotify(nVifCh, pChData, E_SENSOR_FRAME_ACTIVE);
    }

    eRetVal3A = IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_3A, 0, 0);

    if ((pChData->nCtrlFlag & 0x20) && !IspmidLogFlagEnabled(0x8))
        CameraIspAlgo_AWB_SwitchSourceHdrPipe(nSerialCh, pChData);

    DrvIspHdrReadDynamicAlign(hIsp, 0, pChData->IqHDR.nalignGain);

    if ((pChData->nCtrlFlag & 0x1) && pChData->tRefStatisticsBuf.pNE)
        DrvIspDnrReadIqNoiseEst(hIsp, 0, (u16 *)&pChData->IqNE0, pChData->tRefStatisticsBuf.pNE);

    if (g_nIspSkipFuncFlag & 0x200)
    {
        DrvIspApplyIspBypassMode(hIsp);
        IspMidApplyDGainMode(hIsp, 1, 1);
    }

    if (((u32)pChData->nFrameCount < ((g_u32Ispmid1stFrames == (u32)-1) ? 2 : g_u32Ispmid1stFrames)) && pChData->n3DnrLevel)
        Camera3DNR_SoftwareResetFor1stFrame(nDevId, pChData->n3DnrLevel);

    if (((u32)pChData->nFrameCount == ((g_u32Ispmid1stFrames == (u32)-1) ? 2 : g_u32Ispmid1stFrames)) && pChData->n3DnrLevel)
        Camera3DNR_SoftwareResetAfter1stFrame(nDevId, pChData->n3DnrLevel, pChData->nFrameCount, &pChData->tIspAttr);

    if (pChData->n3DnrLevel)
    {
        if ((pChData->n3DnrLevel == 1) || (pChData->n3DnrLevel == 2) || (pChData->n3DnrLevel == 4) || (pChData->n3DnrLevel == 5) || IspmidLogFlagEnabled(0x8000))
            DrvIspTnrEngineUpdate(hIsp, pChData->stDnrAttr.eCompressLevel, pChData->nFrameCount);
    }

    if (ptIspMidHandler->nCmdQBufMode && g_tIspMidHandler[nDevId].pLocalMhalCmdQ)
    {
        CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, CameraIsp_VifCh2IspPipe(pChData), 0);
        CameraIspCmdqBuffer_FinishBufferWrite(pChData);
    }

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
    ProcFrameInfo_t tFrameInfo;
    BufHandle hStatsBuf = NULL;
    ISP_DRV_HANDLE hIsp;
    u64 nNearestFrameID, nMinmumFrameID;
    u32 u32SensorExist;
    u8 nVifCh;
    IspMidWorkResult_e eResult = ISPMID_WORK_FAIL;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;
    u32 nDevId = pChData->nDevId;

    hIsp = DrvIspGetHandle(nDevId);
    pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
    nMetaInfo &= 0xFFFFFFFFFFFFULL;

    if (IspmidLogFlagEnabled(0x1))
        ISPMID_DBG("[%s][Ch:%d, F:%d, %d]\n", __FUNCTION__, nSerialCh, g_tIspMidHandler[nDevId].nRdmaFenceID[0], (u32)nMetaInfo);

    if (!hIsp)
    {
        ISPMID_ERR("%s, NULL handle!\n", __FUNCTION__);
        return -1;
    }

    if (pChData->hHwStatisticsBufPoolHandler)
    {
        hStatsBuf = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);
        if (!hStatsBuf)
        {
            pChData->tDbgInfo.nCtxErrCnt++;
            if ((pChData->tDbgInfo.nCtxErrCnt % 3000) <= 10)
            {
                ISPMID_DBG("[Dev%d] IspDriverThreadWq Info: (%d, %d, %d, %d)\n", nDevId, IspDriverThreadWqStatusNumWorks(nDevId), IspDriverThreadWqStatusWorkCounter(nDevId), IspDriverThreadWqStatusFuncCounter(nDevId), IspDriverThreadWqStatusTimeoutCounter(nDevId));
                ISPMID_DBG("[Dev%d][CMDQ_ID_0] CtxRing Cnt = %d, FDProc Cnt = %d\n", nDevId, IspFrameCtxtRingBufStatus(g_tIspMidHandler[nDevId].hProcFrameQueue[0]), g_tIspMidHandler[nDevId].nFrameDoneProcFrameModeCounter[0]);
                ISPMID_DBG("[Dev%d][CMDQ_ID_0] FD RdmaFence = %d, CMDQ RdmaFence = %d\n", nDevId, (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0], DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0));
                ISPMID_DBG("[%d][Ch%d] BufPool(Get, Put, Used) = (%d, %d, %d)\n", nDevId, nSerialCh, pChData->tDbgInfo.nStatistBufGetCnt, pChData->tDbgInfo.nStatistBufPutCnt, BufPoolGetNumUsed(pChData->hHwStatisticsBufPoolHandler));
                ISPMID_DBG("[%d][Ch%d] Ctx MetaInfo = %lld, FDProc last frame ID = %lld\n", nDevId, nSerialCh, nMetaInfo, pChData->u64FDProcFrameID);
                ISPMID_DBG("[%d][Ch%d] Do3A/IQ FrameCnt = %lld, CtxErrCnt = %d\n\n", nDevId, nSerialCh, pChData->nFrameCount, pChData->tDbgInfo.nCtxErrCnt);
            }
        }
        else
        {
            pChData->tDbgInfo.nStatistBufGetCnt++;
            DrvIspAssignHwStatisticsBuffer(hIsp, BufGetMiuAddr(hStatsBuf), BufGetVirtAddr(hStatsBuf), BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler), 1);
            pChData->hRefStatisticsBufHandler = hStatsBuf;
        }
    }

    DrvIspSetSegRdma2StaEnable(hIsp, 0, 0);

    pChData->tDbgInfo.nContextSwitch++;
    g_tIspMidHandler[nDevId].nRdmaFenceID[0]++;

    memset(&tFrameInfo, 0, sizeof(ProcFrameInfo_t));
    tFrameInfo.nCh = nSerialCh;
    tFrameInfo.nFenceID = g_tIspMidHandler[nDevId].nRdmaFenceID[0];
    tFrameInfo.nFrameID = nMetaInfo;
    tFrameInfo.hStatisBuf = hStatsBuf;
    tFrameInfo.nMloadBufID = -1;
    tFrameInfo.nReOpenedFenceId = pChData->nReOpenedFenceId;

    if (hStatsBuf)
    {
        DrvIspGetStatisticsBufInfo(hIsp, &tFrameInfo.tStatsBufInfo);
        if (tFrameInfo.tStatsBufInfo.pAE0)
            g_tIspMidHandler[nDevId].tMemAlloc.flush_cache(tFrameInfo.tStatsBufInfo.pAE0, DrvIspGetHwStatisticsBufferSize());
    }

    if (pChData->nCntDrop3A)
    {
        tFrameInfo.bBypass3AProc = 1;
        ISPMID_DBG("[%d][%d] Drop 3A = %d\n", nDevId, nSerialCh, pChData->nCntDrop3A);
        pChData->nCntDrop3A--;
        ISPMID_INFO(KERN_WARNING "CmdQ[%d] FID = %d, FDLastFID = %d\n", 0, DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0), g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0]);
    }

    if ((pChData->nCtrlFlag & 0xC) && (pChData->IqNE0.dummy2 != 0xDB))
    {
        tFrameInfo.nMloadBufID = IspMLoadNextFrame(pChData->hMload);
        if (tFrameInfo.nMloadBufID < 0)
            ISPMID_ERR("%s, line:%d\n", __FUNCTION__, 8349);
    }

    if (tFrameInfo.nFrameID < pChData->u64CtxProcFrameID)
    {
        IspMidWorkFlush(&pChData->tIspMidWorkQ);
        ISPMID_DBG("[%d][%d] Flush WQ, LastMeta: %lld, CurMeta: %lld\n", nDevId, nSerialCh, pChData->u64CtxProcFrameID, tFrameInfo.nFrameID);
    }

    u32SensorExist = IspMid_IsSensorBindExist(pChData->nSensorID);
    if (u32SensorExist)
        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    pChData->u64CurVifFrameCnt = DrvVifGetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));
    pChData->u64CtxProcFrameID = tFrameInfo.nFrameID;
    CameraIsp_UpdateFPS(pChData);

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME) && !g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF && g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        if (CameraIspCmdqBuffer_GetNextWrBufPtr(pChData) == -1)
            ISPMID_ERR("Isp cmdq get next write buffer pointer failed\n");
    }

    if (DrvIsp3DnrRotEngineIsTrue(pChData->tIspAttr.eIspRotType))
        DrvIspSegResetById(hIsp, 4);

    Camera3DNR_Init(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pChData->n3DnrLevel);
    pChData->stRotParam.u32RotFrameCount++;

    if (!IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData))
    {
        DrvIspWdrClkEnable(hIsp, 1);
        CameraIspAlgo_WDR_Init(pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);
    }
    else
    {
        DrvIspWdrClkEnable(hIsp, 0);
    }

    CameraIspAlgo_3A_IQ_Config(nSerialCh, pChData, &pChData->tIspAttr);
    CameraIspAlgo_IQ_SizeConfig(nSerialCh, pChData, &pChData->tIspAttr);
    DrvIspLogGamma16to12Enable(hIsp, 0, pChData->tIspAttr.bGamma16to12Enable);
    DrvIspLogGamma16to12Enable(hIsp, 1, pChData->tIspAttr.bGamma16to12Enable);
    DrvIspInOutModeConfig(hIsp, &pChData->tIspAttr, 0, 0);

    DrvIspSetDebugFenceID(hIsp, 11, (DrvIsp3DnrRotEngineIsTrue(pChData->tIspAttr.eIspRotType) && (pChData->tDbgInfo.nContextSwitch == 1)) ? 0x5A5A : 0);

    if (pChData->nCtrlFlag & 0x20)
        CameraIspAlgo_AWB_SwitchSourceHdrPipeFrameMode(nSerialCh, pChData);
    tFrameInfo.eAwbSrcSel = pChData->eAwbSrcSel;

    if (pChData->nCtrlFlag & 0x10)
        CameraIspAlgo_Histo_SwitchSourceHdrPipeFrameMode(nSerialCh, pChData);
    tFrameInfo.eHistoSrcSel = pChData->eHistoSrcSel;

    DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE1, nSerialCh | 0x8000);

    if (pChData->u32CurFrameCnt < 2)
        DrvIspClrCmdqIrq(hIsp, 0x40);

    pChData->nApplyIQFsResult = -1;
    pChData->nApplyDGainResult = -1;
    pChData->nMloadFireResult = -1;

    if ((pChData->nCtrlFlag & 0x3) && (pChData->IqNE0.dummy2 != 0xDB))
    {
        nNearestFrameID = (IspMid_IsSensorBindExist(pChData->nSensorID) && !pChData->bInject3AEn) ? tFrameInfo.nFrameID : pChData->nFrameCount;
        nMinmumFrameID = (nNearestFrameID > 16) ? (nNearestFrameID - 16) : 1;

        while (nNearestFrameID)
        {
            eResult = IspMidWorkExecute(&pChData->tIspMidWorkQ, nNearestFrameID, ISPMID_WORK_PARAM_TYPE_3A, 1, 1);
            if (eResult == ISPMID_WORK_OK)
                break;

            nNearestFrameID--;
            if (nNearestFrameID < nMinmumFrameID)
                break;
        }

        if (CameraCheckChDbgLv(nDevId, nSerialCh, E_CAMERA_DBG_LV_0))
        {
            if (IspMid_IsSensorBindExist(pChData->nSensorID) && !pChData->bInject3AEn)
                ISPMID_DBG("[ApplyWQ][%d][%d]Meta: [%lld][%lld, %lld], Result:(%d, %d, %d)\n", nDevId, nSerialCh, pChData->u64CurVifFrameCnt, tFrameInfo.nFrameID, nNearestFrameID, eResult, pChData->nApplyIQFsResult, pChData->nApplyDGainResult);
            else
                ISPMID_DBG("[ApplyWQ][%d][%d]FID: [%lld][%lld, %lld], Result:(%d, %d, %d)\n", nDevId, nSerialCh, tFrameInfo.nFrameID, pChData->nFrameCount, nNearestFrameID, eResult, pChData->nApplyIQFsResult, pChData->nApplyDGainResult);
        }

        if ((eResult == ISPMID_WORK_FAIL) || pChData->nApplyIQFsResult || pChData->nApplyDGainResult)
        {
            if (!(IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData)
                  && (pChData->nApplyIQFsResult ? (pChData->nCtrlFlag == 0xA) : (pChData->nApplyDGainResult && !(pChData->nCtrlFlag & 0x30)))))
            {
                ISPMID_INFO(KERN_WARNING "[%d] def IQ(%d,%d), Vif: %lld, Meta: %lld, LastFID: %lld(%d,%d,%d)\n", nSerialCh, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index, pChData->u64CurVifFrameCnt, tFrameInfo.nFrameID, nNearestFrameID, eResult, pChData->nApplyIQFsResult, pChData->nApplyDGainResult);
                ISPMID_INFO(KERN_WARNING "[Status: Flag:(0x%x,0x%x), Drop:%d, Bypass:(%d,0x%x)]\n", pChData->nCtrlFlag, pChData->nFlagCus3A, pChData->nCntDrop3A, tFrameInfo.bBypass3AProc, g_Cus3ABypassMode[nDevId][nSerialCh]);

                if (CameraCheckChDbgLv(nDevId, nSerialCh, E_CAMERA_DBG_LV_17))
                {
                    if ((pChData->u32ApplyIQFsLostCnt <= 5) || (pChData->u32ApplyDGainLostCnt <= 5))
                    {
                        ISPMID_ERR("===== [Ch%d] Dump all queue buffer, IQFsLostCnt = %d, DGainLostCnt = %d =====\n", nSerialCh, pChData->u32ApplyIQFsLostCnt, pChData->u32ApplyDGainLostCnt);
                        IspMidWorkDumpQueue(&pChData->tIspMidWorkQ);
                        ISPMID_ERR("===== [Ch%d] ===== Dump all queue buffer End ==========\n", nSerialCh);
                    }
                }
            }

            if (pChData->nApplyIQFsResult)
            {
                pChData->u32ApplyIQFsLostCnt++;
                _CameraIsp_ApplyIQ(&g_tIspMidHandler[nDevId], nSerialCh, 1, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
            }

            if (pChData->nApplyDGainResult)
            {
                pChData->u32ApplyDGainLostCnt++;
                CameraIspApplyLastDgain(nSerialCh, pChData, 1);
            }

            if (pChData->nCtrlFlag & 0xC)
                eResult = ISPMID_WORK_OK;
        }
    }

    if ((g_nIspSkipFuncFlag & 0x200) || !(pChData->nCtrlFlag & 0x3))
    {
        DrvIspApplyIspBypassMode(hIsp);
        IspMidApplyDGainMode(hIsp, 1, 1);
    }

    if (IspmidLogFlagEnabled(0x800))
        CameraIspAlgo_WDR_Init(pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME) && !g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF && g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);
        CameraIspCmdqBuffer_FinishBufferWrite(pChData);
    }

    if ((pChData->tDbgInfo.nContextSwitch <= ((g_u32Ispmid1stFrames == (u32)-1) ? 2 : g_u32Ispmid1stFrames)) && pChData->n3DnrLevel)
    {
        Camera3DNR_SoftwareResetFor1stFrame(nDevId, pChData->n3DnrLevel);
        DrvIspMotionEngineDeInit(hIsp);
    }

    if ((pChData->tDbgInfo.nContextSwitch == ((g_u32Ispmid1stFrames == (u32)-1) ? 3 : (g_u32Ispmid1stFrames + 1))) && pChData->n3DnrLevel)
        Camera3DNR_SoftwareResetAfter1stFrame(nDevId, pChData->n3DnrLevel, pChData->tDbgInfo.nContextSwitch, &pChData->tIspAttr);

    Camera3DNR_Enable(nDevId, pChData->n3DnrLevel, pChData->b3DnrBypass);

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME) && !g_tIspMidHandler[nDevId].nCmdQBufMode && (eResult == ISPMID_WORK_OK) && pCmdqIF)
    {
        if ((pChData->nCtrlFlag & 0xC) && (pChData->IqNE0.dummy2 != 0xDB) && (pChData->nMloadFireResult == 0))
        {
            CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_MLOAD_DONE);
            DrvIspClrCmdqIrq(hIsp, 0x40);
        }
    }

    g_tIspMidHandler[nDevId].nCurSerialCh = nSerialCh;

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
        DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE1, nSerialCh);

    if (IspFrameCtxtRingBufPush(g_tIspMidHandler[nDevId].hProcFrameQueue[0], &tFrameInfo) < 0)
        ISPMID_ERR("[ISPMID] Processing frame queue full.\n");

    return 0;
}

int CameraContextSwitchIspPipeBypass(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo)
{
    ProcFrameInfo_t tFrameInfo;
    ISP_DRV_HANDLE hIsp;
    int iRetVal = 0;
    u32 u32SensorExist;
    u8 nVifCh;
    u32 nDevId = pChData->nDevId;

    hIsp = DrvIspGetHandle(nDevId);
    if (!hIsp)
    {
        ISPMID_ERR("%s, NULL handle!\n", __FUNCTION__);
        return -1;
    }

    pChData->tDbgInfo.nContextSwitch++;
    g_tIspMidHandler[nDevId].nRdmaFenceID[0]++;

    memset(&tFrameInfo, 0, sizeof(ProcFrameInfo_t));
    tFrameInfo.nCh = nSerialCh;
    tFrameInfo.nFenceID = g_tIspMidHandler[nDevId].nRdmaFenceID[0];
    tFrameInfo.nFrameID = nMetaInfo & 0xFFFFFFFFFFFFULL;
    tFrameInfo.nMloadBufID = -1;
    tFrameInfo.nReOpenedFenceId = pChData->nReOpenedFenceId;

    if (tFrameInfo.nFrameID < pChData->u64CtxProcFrameID)
    {
        IspMidWorkFlush(&pChData->tIspMidWorkQ);
        ISPMID_DBG("[%d] LastMeta: %lld, CurMeta: %lld\n", nSerialCh, pChData->u64CtxProcFrameID, tFrameInfo.nFrameID);
    }

    u32SensorExist = IspMid_IsSensorBindExist(pChData->nSensorID);
    if (u32SensorExist)
        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    pChData->u64CurVifFrameCnt = DrvVifGetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));
    pChData->u64CtxProcFrameID = tFrameInfo.nFrameID;
    CameraIsp_UpdateFPS(pChData);

    if (pChData->hHwStatisticsBufPoolHandler)
    {
        BufHandle hStatsBuf = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);

        if (!hStatsBuf)
        {
            ISPMID_ERR("Total_FrameDoneIsr=%d, Ch_FrameDoneIsr=%d\n", DrvIspGetIrqsCnt(pChData->nDevId, 6), DrvIspGetFrameDoneIrqsCnt(pChData->nDevId, nSerialCh));
            ISPMID_ERR("DevId = %d, FrameCtxRing=%d, IspThreadWq=%d\n", nDevId, IspFrameCtxtRingBufStatus(g_tIspMidHandler[nDevId].hProcFrameQueue[0]), IspDriverThreadWqStatusNumWorks(pChData->nDevId));
            ISPMID_ERR("[---%s---], hStatsBuf NULL handle! nCh = %d, Get=%d, Put=%d\n", __FUNCTION__, nSerialCh, pChData->tDbgInfo.nStatistBufGetCnt, pChData->tDbgInfo.nStatistBufPutCnt);
            ISPMID_ERR("nMetaInfo=%lld, ChData-FDProcId=%lld\n", nMetaInfo, pChData->u64FDProcFrameID);
            ISPMID_ERR("FDLastRdmaFenceId=%d, GetRdmaFenceId=%d\n", (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0], DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0));
            ISPMID_ERR("Global FrameCount=%d, ChData-FrameCount=%d\n", g_tIspMidHandler[nDevId].nFrameDoneProcFrameModeCounter[0], pChData->nFrameCount);
            CamOsPanic("BUG_ON(hStatsBuf == NULL); HW buffer can't be NULL");
        }
        else
        {
            DrvIspAssignHwStatisticsBuffer(hIsp, BufGetMiuAddr(hStatsBuf), BufGetVirtAddr(hStatsBuf), BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler), 1);
            pChData->tDbgInfo.nStatistBufGetCnt++;
            pChData->hRefStatisticsBufHandler = hStatsBuf;
            tFrameInfo.hStatisBuf = hStatsBuf;
        }
    }

    Camera3DNR_Init(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pChData->n3DnrLevel);
    Camera3DNR_Enable(nDevId, pChData->n3DnrLevel, pChData->b3DnrBypass);
    DrvIspWdrClkEnable(hIsp, 0);
    DrvIspInOutModeConfig(hIsp, &pChData->tIspAttr, 0, 0);
    CameraIspAlgo_IQ_SizeConfig(nSerialCh, pChData, &pChData->tIspAttr);
    iRetVal = DrvIspApplyIspBypassMode(hIsp);

    g_tIspMidHandler[nDevId].nCurSerialCh = nSerialCh;

    if (IspFrameCtxtRingBufPush(g_tIspMidHandler[nDevId].hProcFrameQueue[0], &tFrameInfo) < 0)
        ISPMID_ERR("[ISPMID] Processing frame queue full.\n");

    return iRetVal;
}

int CameraContextSwitch(u32 nDevId, u32 nSerialCh, u64 nMetaInfo, u16 nDspStartSeg, u16 nDspEndSeg)
{
    int iRetVal = 0;
    IspMidChData_t *pChData;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%u data:%p\n", __FUNCTION__, nSerialCh, pChData);
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
        return -1;
    }

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME)
    {
        g_tIspMidHandler[nDevId].u32CmdQWriteBufIndex = 0;

        if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && !(pChData->nCtrlFlag & 0xA))
            iRetVal = CameraContextSwitchIspPipeBypass(nSerialCh, pChData, nMetaInfo);
        else
            iRetVal = CameraContextSwitchIspPipeActive(nSerialCh, pChData, nMetaInfo);

        if (iRetVal)
            ISPMID_ERR("%s, error!\n", __FUNCTION__);
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return iRetVal;
}

static s32 CameraMemAlloc(u32 nDevId, u8 *pu8Name, u32 nSize, u64 *pPtr)
{
    *pPtr = CamOsMemPhysToMiu(CamOsContiguousMemAlloc(nSize));
    return 0;
}

static s32 CameraMemFree(u32 nDevId, u64 u64MiuAddr)
{
    return CamOsContiguousMemRelease(CamOsMemMiuToPhys(u64MiuAddr)) ? -1 : 0;
}

static void *CameraMemMap(u64 u64MiuAddr, u32 u32Size, u8 bCache)
{
    return CamOsMemMap(CamOsMemMiuToPhys(u64MiuAddr), u32Size, bCache);
}

static void CameraMemUnmap(void *pVirtAddr)
{
    CamOsMemUnmap(pVirtAddr, 0);
}

static s32 CameraFlushCache(void *pVirtAddr, u32 u32Size)
{
    CamOsMemFlush(pVirtAddr, u32Size);
    return 0;
}

int CameraAllocDmaBuffer(u32 nDevId, void *ptMemAlloc, char *pName, u32 nReqSize, ss_phys_addr_t *pPhysAddr, void **pVirtAddr, ss_miu_addr_t *pMiuAddr, u8 bCache)
{
    u64 nMiuAddr = 0;
    s32 ret;

    ISPMID_CHECK_DEV(nDevId, -1);

    ret = g_tIspMidHandler[nDevId].tMemAlloc.alloc(nDevId, (u8 *)pName, nReqSize, &nMiuAddr);
    if (ret)
    {
        ISPMID_ERR("[%s][0x%x] Failed to allocate physical memory, req size = 0x%X, err code = 0x%X\n", __FUNCTION__, (u32)ptMemAlloc, nReqSize, ret);
        return -1;
    }

    *pVirtAddr = g_tIspMidHandler[nDevId].tMemAlloc.map(nMiuAddr, nReqSize, bCache);
    if (!*pVirtAddr)
    {
        g_tIspMidHandler[nDevId].tMemAlloc.free(nDevId, nMiuAddr);
        ISPMID_ERR("[%s][0x%x] Alloc [%s] fail to map Virt=0 from Miu=0x%llx", __FUNCTION__, (u32)ptMemAlloc, pName, nMiuAddr);
        return -1;
    }

    *pMiuAddr = nMiuAddr;
    *pPhysAddr = ptMemAlloc ? nMiuAddr : CamOsMemMiuToPhys(nMiuAddr);

    ISPMID_INFO(KERN_WARNING "[%s][0x%x][%s]Sz=0x%x , Miu=0x%llx, Virt=0x%x\n", __FUNCTION__, (u32)ptMemAlloc, pName, nReqSize, *pMiuAddr, (u32)*pVirtAddr);

    if (IspmidLogFlagEnabled(0x2))
        ISPMID_DBG("[%s][0x%x][%s]Sz=0x%x , Miu=0x%llx, Virt=0x%x\n", __FUNCTION__, (u32)ptMemAlloc, pName, nReqSize, *pMiuAddr, (u32)*pVirtAddr);

    return ret;
}

int CameraFreeDmaBuffer(u32 nDevId, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nBufSize)
{
    g_tIspMidHandler[nDevId].tMemAlloc.flush_cache(pVirt, nBufSize);
    g_tIspMidHandler[nDevId].tMemAlloc.unmap(pVirt);
    g_tIspMidHandler[nDevId].tMemAlloc.free(nDevId, nMiuAddr);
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
        IspMidThreadWqFlush(pChData->nDevId, &g_tIspMidHandler[pChData->nDevId].tSensorWorkQ);

        if (!bReOpenFlag)
        {
            IspFrameCtxtRingBufFlush(g_tIspMidHandler[pChData->nDevId].hProcFrameQueue[0]);
            IspFrameCtxtRingBufFlush(g_tIspMidHandler[pChData->nDevId].hProcFrameQueue[1]);
        }
    }

    IspMidWorkFlush(&pChData->tIspMidWorkQ);

    if (u32OpenCnt == 0)
        IspDriverThreadWqFlush(pChData->nDevId);

    return 0;
}

int CameraIsp_WorkQueueDeInit(IspMidChData_t *pChData, u32 u32OpenCnt)
{
    if (!pChData)
        return -1;

    IspMidWorkDestroy(&pChData->tIspMidWorkQ);

    return 0;
}

int CameraIsp_InitChannelFmt(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    u32 u32InitCtrlFlag;
    u32 nDevId = pChData->nDevId;

    if (!pOpenAttr || !pChData)
        return -1;

    pChData->nFrameCount = g_tIspMidHandler[nDevId].bInject3AEn[pOpenAttr->nSerialCh] ? 1 : 0;
    pChData->tDbgInfo.nCount = 0;
    pChData->tDbgInfo.nContextSwitch = 0;
    pChData->tDbgInfo.nSensorFrameDoneProcExecCnt = 0;
    pChData->tDbgInfo.nStatistBufGetCnt = 0;
    pChData->tDbgInfo.nStatistBufPutCnt = 0;
    pChData->nDebugLevel = g_tIspMidHandler[nDevId].nDebugLevel[pOpenAttr->nSerialCh];

    if (g_tIspMidHandler[nDevId].nCtrlFlag[pOpenAttr->nSerialCh] & 0x80000000)
    {
        g_tIspMidHandler[nDevId].nCtrlFlag[pOpenAttr->nSerialCh] &= ~0x80000000;
        u32InitCtrlFlag = g_tIspMidHandler[nDevId].nCtrlFlag[pOpenAttr->nSerialCh];
    }
    else if (pChData->bChEnabled)
    {
        u32InitCtrlFlag = pChData->nCtrlFlag;
    }
    else
    {
        u32InitCtrlFlag = 0x7F;
    }

    pChData->nCtrlFlag = u32InitCtrlFlag;

    if (IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
        pChData->nCtrlFlag = 0xA;

    if (!pChData->tSrInfo.nAEShutterDelay)
        pChData->nCtrlFlag &= ~0x10;

    if (!IspMid_IsSensorBindExist(pChData->nSensorID))
        pChData->nCtrlFlag &= ~0x70;

    if (IspMid_IsDspMode(pOpenAttr->eMode))
        pChData->nCtrlFlag &= ~0x70;

    if (pOpenAttr->bForce3AEnable || (g_nIspSkipFuncFlag & 0x40000))
        pChData->nCtrlFlag |= 0x70;

    pChData->eRunningMode = pOpenAttr->eMode;

    if ((pOpenAttr->n3DNRLevel == 0) && DrvIsp3DnrRotEngineIsTrue((IspRotationType_e)pOpenAttr->eRotationType))
    {
        pChData->n3DnrLevel = 1;
        pChData->b3DnrBypass = 1;
    }
    else
    {
        pChData->n3DnrLevel = pOpenAttr->n3DNRLevel;
        pChData->b3DnrBypass = (pChData->n3DnrLevel == 0) ? 1 : 0;
    }

    pChData->tSrInfo.nWidth = pOpenAttr->nCropWidth;
    pChData->tSrInfo.nHeight = pOpenAttr->nCropHeight;
    pChData->tSrInfo.nMaxFps = 30;
    pChData->tSrInfo.nMinFps = 5;

    {
        SensorBayerID_e _eIspOpenAttrBayerIdToSensorBayerId[] =
        {
            E_SENSOR_BAYER_RG,
            E_SENSOR_BAYER_GR,
            E_SENSOR_BAYER_BG,
            E_SENSOR_BAYER_GB,
            E_SENSOR_BAYER_BG,
            E_SENSOR_BAYER_GB,
            E_SENSOR_BAYER_BG,
            E_SENSOR_BAYER_GB,
            E_SENSOR_BAYER_GR,
            E_SENSOR_BAYER_RG,
            E_SENSOR_BAYER_GR,
            E_SENSOR_BAYER_RG,
        };

        pChData->tSrInfo.eBayerID = (pOpenAttr->eBayerID == eCamerBayerID_Invalid) ? E_SENSOR_BAYER_RG : _eIspOpenAttrBayerIdToSensorBayerId[pOpenAttr->eBayerID];
    }

    switch (pOpenAttr->ePixelFmt)
    {
        case eCameraPixelFormat_Bayer8BPP:
            pChData->tSrInfo.eDataPrec = E_SENSOR_FMT_RGB_BAYER8;
            break;
        case eCameraPixelFormat_Bayer10BPP:
            pChData->tSrInfo.eDataPrec = E_SENSOR_FMT_RGB_BAYER10;
            break;
        case eCameraPixelFormat_Bayer12BPP:
        case eCameraPixelFormat_BayerFbc12:
            pChData->tSrInfo.eDataPrec = E_SENSOR_FMT_RGB_BAYER12;
            break;
        case eCameraPixelFormat_Bayer16BPP:
            pChData->tSrInfo.eDataPrec = E_SENSOR_FMT_RGB_BAYER16;
            break;
        default:
            break;
    }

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
    ptIspAttr->u32IspRotMaxFps = pOpenAttr->u32MhalRotMaxFps;
    ptIspAttr->bIspRotExtraEn = pOpenAttr->bMhalRotExtraEn;
    ptIspAttr->bIsFrameMode = (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_FRAME) ? 1 : 0;
    ptIspAttr->bIsEnableHdrPipe = IspMid_IsEnableHdrPipe(pOpenAttr->eMode);
    ptIspAttr->bIsPost3DNR = IspMid_IsPost3DNR(pOpenAttr->eMode, pOpenAttr->eHdrType);
    ptIspAttr->bIsDomainYUV = IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL);
    ptIspAttr->bForceIspSclAckEnable = pOpenAttr->u8ForceIspSclAckEnable;
    ptIspAttr->bGamma16to12Enable = IspMid_IsGamma16to12Enable(pOpenAttr->eMode, pOpenAttr->eHdrType, pOpenAttr->ePixelFmt);
    ptIspAttr->bAeEnable = (pChData->nCtrlFlag >> 4) & 0x1;
    ptIspAttr->bAwbEnable = (pChData->nCtrlFlag >> 5) & 0x1;
    ptIspAttr->bAfEnable = (pChData->nCtrlFlag >> 6) & 0x1;
    ptIspAttr->bRdmaY2bEnable = pOpenAttr->tRdmaY2bCfg.bY2bEnable;

    ISPMID_INFO(KERN_WARNING "In (w, h) = (%d, %d), Crop (%d, %d), ROT = %d\n", ptIspAttr->u16InWidth, ptIspAttr->u16InHeight, ptIspAttr->tCrop.w, ptIspAttr->tCrop.h, ptIspAttr->eIspRotType);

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

    memset(&ptIspAttr->tAfWin, 0, sizeof(ptIspAttr->tAfWin));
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

    if (IspMid_IsEnableHdrPipe(pOpenAttr->eMode))
    {
        ptIspAttr->u8AfSource = 0;
        ptIspAttr->u8AeSource = 7;
        ptIspAttr->u8HistoSource = 7;
        ptIspAttr->u8AwbSource = 6;
    }
    else if (IspMid_IsDspMode(pOpenAttr->eMode))
    {
        ptIspAttr->u8AfSource = 2;
        ptIspAttr->u8AeSource = 3;
        ptIspAttr->u8HistoSource = 3;
        ptIspAttr->u8AwbSource = 2;
    }
    else
    {
        ptIspAttr->u8AfSource = 0;
        ptIspAttr->u8AeSource = 5;
        ptIspAttr->u8HistoSource = 5;
        ptIspAttr->u8AwbSource = 4;
    }

    pChData->eAwbSrcSel = ptIspAttr->u8AwbSource;
    pChData->eAwbSrcSelDefaultSe = E_AWB_SOURCE_P0_OBC_BF_HDR;
    pChData->eAwbSrcSelDefaultLe = E_AWB_SOURCE_P1_OBC_BF_HDR;
    pChData->eHistoSrcSel = ptIspAttr->u8HistoSource;

    memcpy(&pChData->tIspAttr, ptIspAttr, sizeof(IspInOutAttr_t));

    return 0;
}

int CameraIsp_HdrPipeAllocateBuffer(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    ss_phys_addr_t nPhysAddr = 0;
    void *pVirtAddr = NULL;
    ss_miu_addr_t nMiuAddr = 0;
    int nReqSize;
    u32 nDevId;
    u32 u32HdrBufHeight;

    if (!pOpenAttr || !pChData || !ptIspAttr)
        return -1;

    nDevId = pChData->nDevId;
    ISPMID_CHECK_DEV(nDevId, -1);

    if (((nPipe == 0) && (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_SINGLE) && IspMid_IsEnableHdrPipe(pOpenAttr->eMode) && (pOpenAttr->eHdrType != eCameraHDRType_DCG))
        || ((g_nIspSkipFuncFlag & 0x400) && (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_FRAME) && !g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr))
    {
        if (gnHdrRingDivider[nDevId])
            g_tIspMidHandler[nDevId].nP1HdrRingHeight = (ptIspAttr->tCrop.h + gnHdrRingDivider[nDevId] - 1) / gnHdrRingDivider[nDevId];
        else
            g_tIspMidHandler[nDevId].nP1HdrRingHeight = ptIspAttr->tCrop.h;

        if (IspmidLogFlagEnabled(0x40) || (g_nIspSkipFuncFlag & 0x400))
        {
            u32HdrBufHeight = ptIspAttr->tCrop.h;
        }
        else
        {
            u32HdrBufHeight = g_tIspMidHandler[nDevId].nP1HdrRingHeight;
            ISPMID_DBG("[%d]HDR Ring Div = %d\n", nDevId, gnHdrRingDivider[nDevId]);
        }

        if (g_nIspSkipFuncFlag & 0x400)
            ptIspAttr->eIspDataPrecision = ISP_DATAPRECISION_16;

        switch (ptIspAttr->eIspDataPrecision)
        {
            case ISP_DATAPRECISION_16:
                nReqSize = (((ptIspAttr->tCrop.w + 7) >> 3) * u32HdrBufHeight) << 4;
                break;
            case ISP_DATAPRECISION_8:
            case ISP_DATAPRECISION_10:
            case ISP_DATAPRECISION_12:
                nReqSize = ((ptIspAttr->tCrop.w + 15) & ~15) * u32HdrBufHeight;
                break;
            default:
                ISPMID_ERR("[%s] data precision error!! fmt: %d\n", __FUNCTION__, ptIspAttr->eIspDataPrecision);
                return -1;
        }

        g_tIspMidHandler[nDevId].tP1Buf.nPitch = (u32)nReqSize / u32HdrBufHeight;
        g_tIspMidHandler[nDevId].tP1Buf.nWidth = ptIspAttr->tCrop.w;
        g_tIspMidHandler[nDevId].tP1Buf.nHeight = ptIspAttr->tCrop.h;

        if (pOpenAttr->nHdrBufAddrByMI)
        {
            g_tIspMidHandler[nDevId].tP1Buf.pVirt = NULL;
            g_tIspMidHandler[nDevId].tP1Buf.nPhysAddr = pOpenAttr->nHdrBufAddrByMI;
            g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr = pOpenAttr->nHdrBufAddrByMI;
        }
        else
        {
            char stName0[] = "HDR0_BUF";
            char stName1[] = "HDR1_BUF";
            char *pName = (nDevId == 1) ? stName1 : stName0;

            if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, pName, nReqSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, 0) == 0)
            {
                g_tIspMidHandler[nDevId].tP1Buf.pVirt = pVirtAddr;
                g_tIspMidHandler[nDevId].tP1Buf.nPhysAddr = nPhysAddr;
                g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr = nMiuAddr;
                g_tIspMidHandler[nDevId].tP1Buf.nBufSize = nReqSize;

                if (g_nIspSkipFuncFlag & 0x400)
                    memset(pVirtAddr, 0, nReqSize);
            }
            else
            {
                memset(&g_tIspMidHandler[nDevId].tP1Buf, 0, sizeof(FrameBufferInfo_t));
                ISPMID_ERR("[%s] Fail to allocate HDR buffer!!!!!\n", __FUNCTION__);
                return -1;
            }
        }

        ISPMID_INFO(KERN_WARNING "[%s] BufSize = 0x%x, Addr = 0x%llx\n", __FUNCTION__, nReqSize, g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr);
    }

    return 0;
}

int CameraIsp_HdrPipeReleaseBuffer(u32 nPipe, IspMidChData_t *pChData)
{
    u32 nDevId = pChData->nDevId;

    if ((nPipe == 0) && (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) && IspMid_IsEnableHdrPipe(pChData->eRunningMode) && (pChData->tIspAttr.eHdrType != eIspHDRType_DCG))
    {
        if (g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr && g_tIspMidHandler[nDevId].tP1Buf.pVirt)
            CameraFreeDmaBuffer(nDevId, g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr, g_tIspMidHandler[nDevId].tP1Buf.pVirt, g_tIspMidHandler[nDevId].tP1Buf.nBufSize);

        memset(&g_tIspMidHandler[nDevId].tP1Buf, 0, sizeof(FrameBufferInfo_t));
    }

    return 0;
}

int CameraIsp_HdrPipeInit(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    ISP_DRV_HANDLE hIsp;
    u32 nDevId = pChData->nDevId;

    if (!pOpenAttr || !pChData || !ptIspAttr)
        return -1;

    hIsp = DrvIspGetHandle(nDevId);

    if ((nPipe == 0) && (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_SINGLE))
    {
        if (IspMid_IsEnableHdrPipe(pOpenAttr->eMode))
        {
            if (pOpenAttr->eHdrType == eCameraHDRType_DCG)
            {
                DrvIspRawStorePipeDisable(hIsp, 1);
                DrvIspRawFetchPipeDisable(hIsp, 1);
            }
            else
            {
                if ((g_tIspMidHandler[nDevId].tP1Buf.nWidth < ptIspAttr->tCrop.w) || (g_tIspMidHandler[nDevId].tP1Buf.nHeight < ptIspAttr->tCrop.h))
                {
                    ISPMID_DBG("%s,line:%d error!", __FUNCTION__, 10485);
                    return -1;
                }

                ISPMID_INFO(KERN_WARNING "HDR_P1 (w,h) = (%d, %d), Depth = %d\n", g_tIspMidHandler[nDevId].tP1Buf.nWidth, g_tIspMidHandler[nDevId].tP1Buf.nHeight, ptIspAttr->eIspDataPrecision);

                DrvIspDmaDoubleBuffEnable(hIsp, 0, 0);
                DrvIspDmaWdmaFifoConfig(hIsp, 1);

                {
                    CameraRawStoreCfg_t tRawStoreCfg;

                    memset(&tRawStoreCfg, 0, sizeof(CameraRawStoreCfg_t));
                    switch (ptIspAttr->eIspDataPrecision)
                    {
                        case ISP_DATAPRECISION_8:
                            tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer8BPP;
                            ISPMID_INFO(KERN_WARNING "HDR 8-bits\n");
                            break;
                        case ISP_DATAPRECISION_10:
                            tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
                            ISPMID_INFO(KERN_WARNING "HDR 10-bits\n");
                            break;
                        case ISP_DATAPRECISION_12:
                            tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                            ISPMID_INFO(KERN_WARNING "HDR 12-bits\n");
                            break;
                        case ISP_DATAPRECISION_16:
                            tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                            ISPMID_INFO(KERN_WARNING "HDR 16-bits\n");
                            break;
                        case ISP_DATAPRECISION_FBC_12:
                            tRawStoreCfg.ePixelFmt = eCameraPixelFormat_BayerFbc12;
                            ISPMID_INFO(KERN_WARNING "HDR FBC12\n");
                            break;
                        default:
                            ISPMID_ERR("[%s] data precision error!! fmt: %d\n", __FUNCTION__, ptIspAttr->eIspDataPrecision);
                            break;
                    }

                    tRawStoreCfg.eIspDataPrecision = ptIspAttr->eIspDataPrecision;
                    tRawStoreCfg.eBayerID = (CameraBayerID_e)ptIspAttr->eSnrBayerID;
                    tRawStoreCfg.nWidth = g_tIspMidHandler[nDevId].tP1Buf.nWidth;
                    tRawStoreCfg.nHeight = g_tIspMidHandler[nDevId].tP1Buf.nHeight;
                    tRawStoreCfg.nPitch[0] = g_tIspMidHandler[nDevId].tP1Buf.nPitch;
                    tRawStoreCfg.nPhysAddr[0] = g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr;
                    tRawStoreCfg.nIsRawStoreAutoMode = 1;
                    tRawStoreCfg.nIsRawStoreRingMode = gnHdrRingDivider[nDevId] ? 1 : 0;
                    CameraIsp_RawStoreConfig(nDevId, eRawStoreNode_P1HEAD, &tRawStoreCfg);
                }

                {
                    CameraRawFetchCfg_t tRawFetchCfg;

                    memset(&tRawFetchCfg, 0, sizeof(CameraRawFetchCfg_t));
                    switch (ptIspAttr->eIspDataPrecision)
                    {
                        case ISP_DATAPRECISION_8:
                            tRawFetchCfg.ePixelFmt = eCameraPixelFormat_Bayer8BPP;
                            ISPMID_INFO(KERN_WARNING "HDR 8-bits\n");
                            break;
                        case ISP_DATAPRECISION_10:
                            tRawFetchCfg.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
                            ISPMID_INFO(KERN_WARNING "HDR 10-bits\n");
                            break;
                        case ISP_DATAPRECISION_12:
                            tRawFetchCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                            ISPMID_INFO(KERN_WARNING "HDR 12-bits\n");
                            break;
                        case ISP_DATAPRECISION_16:
                            tRawFetchCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                            ISPMID_INFO(KERN_WARNING "HDR 16-bits\n");
                            break;
                        case ISP_DATAPRECISION_FBC_12:
                            tRawFetchCfg.ePixelFmt = eCameraPixelFormat_BayerFbc12;
                            ISPMID_INFO(KERN_WARNING "HDR FBC12\n");
                            break;
                        default:
                            ISPMID_ERR("[%s] data precision error!! fmt: %d\n", __FUNCTION__, ptIspAttr->eIspDataPrecision);
                            break;
                    }

                    tRawFetchCfg.eBayerID = (CameraBayerID_e)ptIspAttr->eSnrBayerID;
                    tRawFetchCfg.nWidth = g_tIspMidHandler[nDevId].tP1Buf.nWidth;
                    tRawFetchCfg.nHeight = g_tIspMidHandler[nDevId].tP1Buf.nHeight;
                    tRawFetchCfg.nPitch = g_tIspMidHandler[nDevId].tP1Buf.nPitch;
                    tRawFetchCfg.nStartX = 0;
                    tRawFetchCfg.nPhysAddr = g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr;
                    tRawFetchCfg.nIsRawFetchAutoMode = 1;
                    tRawFetchCfg.nIsRawFetchRingMode = gnHdrRingDivider[nDevId] ? 1 : 0;
                    tRawFetchCfg.eHdrType = (CameraHDRType_e)ptIspAttr->eHdrType;
                    CameraIsp_RawFetchConfig(nDevId, eRawFetchNode_P1HEAD, &tRawFetchCfg);
                }
            }
        }

        DrvIspRawStorePipeDisable(hIsp, 0);
        DrvIspRawFetchPipeDisable(hIsp, 0);
    }

    return 0;
}

int CameraIsp_HdrPipeDeInit(u32 nPipe, IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);

    if (!pChData || !hIsp)
        return -1;

    DrvIspDmaDoubleBuffEnable(hIsp, nPipe, 0);

    switch (IspMid_GetCtrlMode(pChData->eRunningMode))
    {
        case E_CTRL_REALTIME_SINGLE:
            if ((nPipe == 0) && IspMid_IsEnableHdrPipe(pChData->eRunningMode))
            {
                if (pChData->tIspAttr.eHdrType == eIspHDRType_DCG)
                {
                    DrvIspHdrEngineEnable(hIsp, 0);
                }
                else
                {
                    DrvIspRawStorePipeDisable(hIsp, 1);
                    DrvIspRawFetchPipeDisable(hIsp, 1);
                    DrvIspDmaFbcEnable(hIsp, 1, 0);
                    DrvIspDmaFbdEnable(hIsp, 1, 0);
                    DrvIspDmaWdmaFifoConfig(hIsp, 0);
                    DrvIspHdrEngineEnable(hIsp, 0);
                    DrvIspDmaRingBufferEnable(hIsp, 1, 0);
                    DrvIspDmaFetchRingBufferEnable(hIsp, 1, 0);
                    DrvIspWdmaSetFrameIndexMode(hIsp, 1, 0);
                    DrvIspRdmaSetFrameIndexMode(hIsp, 1, 0);
                }
            }
            break;

        case E_CTRL_FRAME:
            if (nPipe == 0)
            {
                if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
                {
                    DrvIspRawFetchPipeDisable(hIsp, 0);
                    DrvIspRawFetchPipeDisable(hIsp, 1);
                    DrvIspDmaFbdEnable(hIsp, 0, 0);
                    DrvIspDmaFbdEnable(hIsp, 1, 0);
                    DrvIspHdrEngineEnable(hIsp, 0);
                    DrvIspDmaRingBufferEnable(hIsp, 1, 0);
                    DrvIspDmaFetchRingBufferEnable(hIsp, 1, 0);
                }
                else
                {
                    DrvIspRawFetchPipeDisable(hIsp, 0);
                    DrvIspDmaFbdEnable(hIsp, 0, 0);
                }
            }
            else
            {
                DrvIspRawFetchPipeDisable(hIsp, 0);
                DrvIspDmaFbdEnable(hIsp, 0, 0);
            }
            break;

        default:
            break;
    }

    DrvIspDmaDoubleBuffEnable(hIsp, nPipe, 1);

    return 0;
}

int _CameraIspGetRawFetchPathByNode(CameraRawFetchNode_e eNode, u32 *pnRawFetchCh, EXTRDMA_PATH *peExtRdmaPath)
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

int CameraIsp_RawFetchConfig(u32 nDevId, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    u32 nRawFetchCh = 0;
    IspRdmaCfg_t tIspRawFetchCfg;
    EXTRDMA_PATH eExtRdmaPath = ISP_RDMA_SEG_DISABLE;

    if (!hIsp || !ptRawFetchCfg)
        return -1;

    memset(&tIspRawFetchCfg, 0, sizeof(IspRdmaCfg_t));

    if (_CameraIspGetRawFetchPathByNode(eRawFetchNode, &nRawFetchCh, &eExtRdmaPath) == -1)
        return -1;

    switch (ptRawFetchCfg->ePixelFmt)
    {
        case eCameraPixelFormat_Bayer8BPP:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_8;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
            break;
        case eCameraPixelFormat_Bayer10BPP:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_10;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
            break;
        case eCameraPixelFormat_Bayer12BPP:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_12;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
            break;
        case eCameraPixelFormat_YUYV:
        case eCameraPixelFormat_NV12:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_YUV;
            if (ptRawFetchCfg->tY2bCfg.bY2bEnable)
                tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
            break;
        case eCameraPixelFormat_BayerFbc12:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
            break;
        case eCameraPixelFormat_Bayer16BPP_Mode2:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16_MODE2;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
            break;
        case eCameraPixelFormat_ARGB8888:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_ARGB8888;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_YUV;
            break;
        case eCameraPixelFormat_RGB101010:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_ARGB101010;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_YUV;
            break;
        case eCameraPixelFormat_Bayer16BPP:
        default:
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
            tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
            break;
    }

    if (eExtRdmaPath == ISP_RDMA_SEG_DISABLE)
    {
        if (ptRawFetchCfg->nIsRawFetchRingMode && ptRawFetchCfg->nIsRawFetchAutoMode
            && ((tIspRawFetchCfg.eIspDataPrecision == ISP_DATAPRECISION_10) || (tIspRawFetchCfg.eIspDataPrecision == ISP_DATAPRECISION_12)))
            tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;

        if (tIspRawFetchCfg.eIspDataPrecision == ISP_DATAPRECISION_FBC_12)
        {
            DrvIspDmaFbdFrameWidth(hIsp, nRawFetchCh, ptRawFetchCfg->nWidth - ptRawFetchCfg->nStartX);
            DrvIspDmaFbdEnable(hIsp, nRawFetchCh, 1);
        }
        else
        {
            DrvIspDmaFbdEnable(hIsp, nRawFetchCh, 0);
        }
    }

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
        case eCamerBayerID_GB:
        default:
            tIspRawFetchCfg.eBayerId = BAYER_GB;
            break;
    }

    switch (ptRawFetchCfg->eYuvOrder)
    {
        case E_CAMERA_YUV422_YUYV:
        case E_CAMERA_YUV422_YVYU:
            tIspRawFetchCfg.eYuvOrder = YUV422_YC;
            break;
        default:
            tIspRawFetchCfg.eYuvOrder = YUV422_CY;
            break;
    }

    tIspRawFetchCfg.tPipeExtCfg.nWdmaGenVsyncLineToRdma = 4;
    if (ptRawFetchCfg->eHdrType != eCameraHDRType_VC)
    {
        tIspRawFetchCfg.tPipeExtCfg.nRdmaVsyncFromLineOrExt = 1;
        tIspRawFetchCfg.tPipeExtCfg.nRdmaAutoTriggerModeSelect = 0;
    }
    else
    {
        tIspRawFetchCfg.tPipeExtCfg.nRdmaVsyncFromLineOrExt = 0;
        tIspRawFetchCfg.tPipeExtCfg.nRdmaAutoTriggerModeSelect = 1;
    }

    if (ptRawFetchCfg->tY2bCfg.bY2bEnable)
    {
        tIspRawFetchCfg.tY2bCfg.bY2bEnable = ptRawFetchCfg->tY2bCfg.bY2bEnable;
        tIspRawFetchCfg.tY2bCfg.bDiEnable = ptRawFetchCfg->tY2bCfg.bDiEnable;
        tIspRawFetchCfg.tY2bCfg.bSwapYC = ptRawFetchCfg->tY2bCfg.bSwapYC;
        tIspRawFetchCfg.tY2bCfg.bSwapUV = ptRawFetchCfg->tY2bCfg.bSwapUV;
        tIspRawFetchCfg.tY2bCfg.eMode = ptRawFetchCfg->tY2bCfg.eMode;
    }

    tIspRawFetchCfg.eCompressMode = ptRawFetchCfg->eCompressMode;
    if (tIspRawFetchCfg.eCompressMode == E_MHAL_COMPRESS_MODE_TO_6BIT)
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_CE_6;
    else if (tIspRawFetchCfg.eCompressMode == E_MHAL_COMPRESS_MODE_SFBC0)
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_48;

    tIspRawFetchCfg.eCrcMode = ptRawFetchCfg->eCrcMode;

    DrvIspRdmaGetMiuReqParam(ptRawFetchCfg->nWidth, ptRawFetchCfg->nHeight, &tIspRawFetchCfg.u8MiuReqThrd, &tIspRawFetchCfg.u8MiuReqMax);

    if (ptRawFetchCfg->nPitch && ptRawFetchCfg->nWidth && ptRawFetchCfg->nHeight)
    {
        tIspRawFetchCfg.u32Width = ptRawFetchCfg->nWidth;
        tIspRawFetchCfg.u32Height = ptRawFetchCfg->nHeight;
        tIspRawFetchCfg.u32Pitch = ptRawFetchCfg->nPitch;
        tIspRawFetchCfg.u32StartX = ptRawFetchCfg->nStartX;
        tIspRawFetchCfg.nIsHeadTail = 1;
        tIspRawFetchCfg.nIsRawFetchAutoMode = ptRawFetchCfg->nIsRawFetchAutoMode;
        tIspRawFetchCfg.nIsRawFetchRingMode = ptRawFetchCfg->nIsRawFetchRingMode;

        if (DrvIspIsSegExtDma() && (eExtRdmaPath != ISP_RDMA_SEG_DISABLE))
        {
            DrvIspSegExtRdmaConfig(hIsp, eExtRdmaPath, &tIspRawFetchCfg);
            DrvIspSegExtRdmaRawFetchBaseAddr(hIsp, eExtRdmaPath, ptRawFetchCfg->nPhysAddr);
        }
        else
        {
            DrvIspRawFetchPipeConfig(hIsp, nRawFetchCh, &tIspRawFetchCfg);
        }
    }

    if (ptRawFetchCfg->nPhysAddr && (eExtRdmaPath == ISP_RDMA_SEG_DISABLE))
    {
        ss_miu_addr_t u32TempMiuAddr = ptRawFetchCfg->nPhysAddr;

        DrvIspRdmaMiuSel(hIsp, nRawFetchCh, (u32TempMiuAddr >= GetMiuSelBoundry()) ? 1 : 0);

        if (ptRawFetchCfg->nIsRawFetchRingMode && !IspmidLogFlagEnabled(0x40))
        {
            DrvIspRdmaSetFrameIndexMode(hIsp, nRawFetchCh, 1);
            DrvIspDmaFetchSetRingBufferSize(hIsp, nRawFetchCh, (ptRawFetchCfg->nHeight ? g_tIspMidHandler[nDevId].nP1HdrRingHeight : g_tIspMidHandler[nDevId].tP1Buf.nHeight) - 1);
            DrvIspDmaFetchRingBufferEnable(hIsp, nRawFetchCh, 1);
            DrvIspRdmaUpdateBaseAddrEx(hIsp, nRawFetchCh, u32TempMiuAddr, 0);
            DrvIspRdmaUpdateBaseAddrEx(hIsp, nRawFetchCh, u32TempMiuAddr, 1);
        }
        else
        {
            DrvIspRdmaSetFrameIndexMode(hIsp, nRawFetchCh, 0);
            DrvIspDmaFetchRingBufferEnable(hIsp, nRawFetchCh, 0);
            DrvIspRawFetchPipeUpdateAddr(hIsp, nRawFetchCh, u32TempMiuAddr);
        }

        DrvIspRawFetchPipeEnable(hIsp, nRawFetchCh);
    }

    return 0;
}

int CameraRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    int ret;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
    if (g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF)
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);
        ret = CameraIsp_RawFetchConfig(nDevId, eRawFetchNode, ptRawFetchCfg);
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
    }
    else
    {
        if (!pCmdqIF)
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);

        ret = CameraIsp_RawFetchConfig(nDevId, eRawFetchNode, ptRawFetchCfg);
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return ret;
}

int CameraRawFetchTrigger(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eNode, u16 nDspStartSeg, u16 nDspEndSeg)
{
    int ret = 0;
    unsigned int nRawFetchCh = 0;
    ISP_DRV_HANDLE hIsp;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;
    IspMidChData_t *pChData;
    EXTRDMA_PATH eExtRdmaPath = ISP_RDMA_SEG_DISABLE;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    hIsp = DrvIspGetHandle(nDevId);
    if (!hIsp)
    {
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
        return -1;
    }

    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
    if (!pChData || !pChData->bChEnabled)
    {
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
        return -1;
    }

    if (_CameraIspGetRawFetchPathByNode(eNode, &nRawFetchCh, &eExtRdmaPath) == -1)
    {
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
        return -1;
    }

    pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
    if (g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF)
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);

        if (eExtRdmaPath == ISP_RDMA_SEG_DISABLE)
            DrvIspRawFetchPipeTrigger(hIsp, nRawFetchCh);
        else
            DrvIspSegExtRdmaRawFetchTrigger(hIsp, eExtRdmaPath);

        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
    }
    else if (pCmdqIF)
    {
        if (eExtRdmaPath == ISP_RDMA_SEG_DISABLE)
            CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, nRawFetchCh, 0);

        if (!IspMid_IsDspMode(pChData->eRunningMode) && (nRawFetchCh == 0))
            DrvIspClrCmdqIrq(hIsp, 0x1);

        if (eExtRdmaPath == ISP_RDMA_SEG_DISABLE)
            DrvIspRawFetchPipeTrigger(hIsp, nRawFetchCh);
        else
            DrvIspSegExtRdmaRawFetchTrigger(hIsp, eExtRdmaPath);
    }
    else
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);

        if (eExtRdmaPath == ISP_RDMA_SEG_DISABLE)
            DrvIspRawFetchPipeTrigger(hIsp, nRawFetchCh);
        else
            DrvIspSegExtRdmaRawFetchTrigger(hIsp, eExtRdmaPath);
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return ret;
}

int CameraRawFetchWaitDone(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eNode, u16 nDspStartSeg, u16 nDspEndSeg, u16 u16IsMutextLock)
{
    int ret = 0;
    unsigned int nRawFetchCh = 0;
    ISP_DRV_HANDLE hIsp;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;
    IspMidChData_t *pChData;
    EXTRDMA_PATH eExtRdmaPath = ISP_RDMA_SEG_DISABLE;

    if (u16IsMutextLock)
        CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    hIsp = DrvIspGetHandle(nDevId);
    if (!hIsp)
    {
        ret = -1;
        goto RawFetchWaitDone_End;
    }

    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
    if (!pChData || !pChData->bChEnabled)
    {
        ret = -1;
        goto RawFetchWaitDone_End;
    }

    if (_CameraIspGetRawFetchPathByNode(eNode, &nRawFetchCh, &eExtRdmaPath) == -1)
    {
        ret = -1;
        goto RawFetchWaitDone_End;
    }

    pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
    if (!g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF)
    {
        if (IspMid_IsDspMode(pChData->eRunningMode))
        {
            if ((nDspEndSeg >= 1) && (nDspEndSeg <= 4))
            {
                if (((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 0) && (nRawFetchCh == 0))
                    || ((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 1) && (nRawFetchCh == 1)))
                {
                    IspCmdqIrqEvent_e eIrqEvent;
                    u32 nVpeCmdQId;

                    if ((nDspStartSeg <= 4) && (nDspEndSeg == 4))
                    {
                        nVpeCmdQId = 0;
                        DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE1, nSerialCh | 0x4000);
                        DrvIspSetDebugFenceID(hIsp, 12, 0);
                    }
                    else
                    {
                        nVpeCmdQId = 1;
                        DrvIspSetDebugFenceID(hIsp, 3, nSerialCh | 0x4000);
                        DrvIspSetDebugFenceID(hIsp, 13, 0);
                    }

                    switch (nDspEndSeg)
                    {
                        case 1:
                            eIrqEvent = E_ISP_CMDQ_IRQ_IDLE0;
                            break;
                        case 2:
                            eIrqEvent = E_ISP_CMDQ_IRQ_IDLE1;
                            break;
                        case 3:
                            eIrqEvent = E_ISP_CMDQ_IRQ_IDLE2;
                            break;
                        default:
                            eIrqEvent = E_ISP_CMDQ_IRQ_IDLE3;
                            break;
                    }

                    DrvIspClrCmdqIrq(hIsp, eIrqEvent);
                    CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, eIrqEvent);
                    DrvIspClrCmdqIrq(hIsp, eIrqEvent);

                    if (nVpeCmdQId == 0)
                    {
                        DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0, g_tIspMidHandler[nDevId].nRdmaFenceID[0]);
                        DrvIspExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 0);
                        DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE1, nSerialCh);
                    }
                    else
                    {
                        DrvIspSetDebugFenceID(hIsp, 5, g_tIspMidHandler[nDevId].nRdmaFenceID[1]);
                        DrvIspSetDebugFenceID(hIsp, 3, nSerialCh);
                    }

                    if (eExtRdmaPath == ISP_RDMA_SEG_DISABLE)
                    {
                        CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, 0, 1);
                        if ((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 1) && (nRawFetchCh == 1))
                            CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, 1, 1);
                    }
                }
            }
            else if ((nDspStartSeg == 0) && (nDspEndSeg == 0))
            {
                if ((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 0) && (nRawFetchCh == 1))
                {
                    IspCmdqIrqEvent_e eIrqEvent = E_ISP_CMDQ_IRQ_RDMA1_DONE;
                    u32 nVpeCmdQId = 1;

                    DrvIspSetDebugFenceID(hIsp, 3, nSerialCh | 0x4000);
                    DrvIspSetDebugFenceID(hIsp, 13, 0);
                    DrvIspClrCmdqIrq(hIsp, 0x100);
                    CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, eIrqEvent);
                    DrvIspClrCmdqIrq(hIsp, 0x100);
                    DrvIspSetDebugFenceID(hIsp, 5, g_tIspMidHandler[nDevId].nRdmaFenceID[nVpeCmdQId]);
                    DrvIspSetDebugFenceID(hIsp, 3, nSerialCh);

                    if (eExtRdmaPath == ISP_RDMA_SEG_DISABLE)
                        CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, 1, 1);
                }
            }
        }
        else
        {
            if (((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 0) && (nRawFetchCh == 0))
                || ((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 1) && (nRawFetchCh == 1)))
            {
                DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE1, nSerialCh | 0x4000);
                DrvIspSetDebugFenceID(hIsp, 12, 0);

                if (nRawFetchCh == 0)
                {
                    CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_RDMA0_DONE);
                    DrvIspClrCmdqIrq(hIsp, 0x200);
                }

                CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE);
                DrvIspClrCmdqIrq(hIsp, 0x1);
                DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0, g_tIspMidHandler[nDevId].nRdmaFenceID[0]);
                DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE1, nSerialCh);
                DrvIspExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 0);

                CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, 0, 1);
                if ((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 1) && (nRawFetchCh == 1))
                    CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, 1, 1);
            }
        }
    }

RawFetchWaitDone_End:
    if (u16IsMutextLock)
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return ret;
}

int CameraIsp_RawStoreConfig(u32 nDevId, CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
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
        case eRawStoreNode_WDMA_PIPE:
            tIspRawStoreCfg.nIsHeadTail = 1;
            nRawStoreCh = ptRawStoreCfg->nWdmaPipeId;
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
        case eCameraPixelFormat_BayerFbc12:
            ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
            break;
        case eCameraPixelFormat_Bayer16BPP:
        case eCameraPixelFormat_YUYV:
        case eCameraPixelFormat_NV12:
        default:
            ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_16;
            break;
    }

    if (ptRawStoreCfg->nIsRawStoreRingMode && ptRawStoreCfg->nIsRawStoreAutoMode
        && ((ptRawStoreCfg->eIspDataPrecision == ISP_DATAPRECISION_10) || (ptRawStoreCfg->eIspDataPrecision == ISP_DATAPRECISION_12)))
        ptRawStoreCfg->eIspDataPrecision = ISP_DATAPRECISION_FBC_12;

    if (ptRawStoreCfg->eIspDataPrecision == ISP_DATAPRECISION_FBC_12)
        DrvIspDmaFbcEnable(hIsp, nRawStoreCh, 1);
    else
        DrvIspDmaFbcEnable(hIsp, nRawStoreCh, 0);

    DrvIspWdmaGetMiuReqParam(eRawStoreNode, ptRawStoreCfg->nIsRawStoreRingMode, ptRawStoreCfg->nIsRawStoreAutoMode, &tIspRawStoreCfg.u8MiuReqThrd, &tIspRawStoreCfg.u8MiuReqMax);

    if (ptRawStoreCfg->nPitch[0] && ptRawStoreCfg->nWidth && ptRawStoreCfg->nHeight)
    {
        tIspRawStoreCfg.u32Width = ptRawStoreCfg->nWidth;
        tIspRawStoreCfg.u32Height = ptRawStoreCfg->nHeight;
        tIspRawStoreCfg.eIspDataPrecision = ptRawStoreCfg->eIspDataPrecision;
        tIspRawStoreCfg.nIsRawStoreAutoMode = ptRawStoreCfg->nIsRawStoreAutoMode;
        DrvIspRawStorePipeConfig(hIsp, nRawStoreCh, &tIspRawStoreCfg);
    }

    if (ptRawStoreCfg->nPhysAddr[0])
    {
        ss_miu_addr_t u32TempMiuAddr = ptRawStoreCfg->nPhysAddr[0];

        DrvIspWdmaMiuSel(hIsp, nRawStoreCh, (u32TempMiuAddr >= GetMiuSelBoundry()) ? 1 : 0);

        if (ptRawStoreCfg->nIsRawStoreRingMode && !IspmidLogFlagEnabled(0x40))
        {
            DrvIspWdmaSetFrameIndexMode(hIsp, nRawStoreCh, 1);
            DrvIspDmaSetRingBufferSize(hIsp, nRawStoreCh, (ptRawStoreCfg->nHeight ? g_tIspMidHandler[nDevId].nP1HdrRingHeight : g_tIspMidHandler[nDevId].tP1Buf.nHeight) - 1);
            DrvIspDmaRingBufferEnable(hIsp, nRawStoreCh, 1);
            DrvIspWdmaUpdateBaseAddrEx(hIsp, nRawStoreCh, u32TempMiuAddr, 0);
            DrvIspWdmaUpdateBaseAddrEx(hIsp, nRawStoreCh, u32TempMiuAddr, 1);
        }
        else
        {
            DrvIspWdmaSetFrameIndexMode(hIsp, nRawStoreCh, 0);
            DrvIspDmaRingBufferEnable(hIsp, nRawStoreCh, 0);
            DrvIspRawStorePipeUpdateAddr(hIsp, nRawStoreCh, u32TempMiuAddr);
        }

        DrvIspRawStorePipeEnable(hIsp, nRawStoreCh);
    }

    return 0;
}

inline void CameraISP_ImageStoreLineCntHitProc(void *pData, void *pParam)
{
    IspMidChData_t *pChData = (IspMidChData_t *)pData;

    CamOsMutexLock(&g_tIspMidHandler[pChData->nDevId].tGlobalLock);

    if (!pChData || !pChData->bChEnabled)
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 11398);
    else
        pChData->nIspImageStoreCounter++;

    CamOsMutexUnlock(&g_tIspMidHandler[pChData->nDevId].tGlobalLock);
}

int CameraRawStore(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    int ret = 0;
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    IspMidChData_t *pChData = NULL;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;
    MS_BOOL bForceRiuEnable;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    if (eNode != eRawStoreNode_ISP1OUT)
    {
        pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
        if (!hIsp || !pChData || !pChData->bChEnabled)
        {
            CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
            return -1;
        }
    }

    switch (eNode)
    {
        case eRawStoreNode_ISPOUT:
        case eRawStoreNode_RGBIR_IR_ONLY:
        case eRawStoreNode_ISPOUT_CROP:
        case eRawStoreNode_ISP1OUT:
        case eRawStoreNode_EXT_WDMA_HDROUT:
        case eRawStoreNode_EXT_WDMA_BF_3DNR:
        case eRawStoreNode_EXT_WDMA_BF_WDR:
        case eRawStoreNode_EXT_WDMA_BF_RGB2YUV:
        {
            ISP_EXT_WDMA_ATTR tIspExtWdmaAttr;

            memset(&tIspExtWdmaAttr, 0, sizeof(ISP_EXT_WDMA_ATTR));

            switch (ptRawStoreCfg->eYuvOrder)
            {
                case E_CAMERA_YUV422_YVYU:
                    tIspExtWdmaAttr.bSwapUV = 1;
                    break;
                case E_CAMERA_YUV422_VYUY:
                    tIspExtWdmaAttr.bSwapYC = 1;
                    tIspExtWdmaAttr.bSwapUV = 1;
                    break;
                case E_CAMERA_YUV422_UYVY:
                    tIspExtWdmaAttr.bSwapYC = 1;
                    break;
                default:
                    break;
            }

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

            tIspExtWdmaAttr.nExtWdmaMiuAddr[0] = ptRawStoreCfg->nPhysAddr[0];
            tIspExtWdmaAttr.nExtWdmaMiuAddr[1] = ptRawStoreCfg->nPhysAddr[1];
            tIspExtWdmaAttr.nExtWdmaMiuAddr[2] = ptRawStoreCfg->nPhysAddr[2];
            tIspExtWdmaAttr.nExtWdmaMiuPitch[0] = ptRawStoreCfg->nPitch[0];
            tIspExtWdmaAttr.nExtWdmaMiuPitch[1] = ptRawStoreCfg->nPitch[1];
            tIspExtWdmaAttr.nExtWdmaMiuPitch[2] = ptRawStoreCfg->nPitch[2];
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

            tIspExtWdmaAttr.eCompressMode = ptRawStoreCfg->eCompressMode;
            tIspExtWdmaAttr.eCrcMode = ptRawStoreCfg->eCrcMode;
            memcpy(&tIspExtWdmaAttr.tExtWdmaCrop, &ptRawStoreCfg->tExtWdmaCrop, sizeof(ISP_WDMA_CROP_RANGE));

            switch (eNode)
            {
                case eRawStoreNode_ISPOUT:
                case eRawStoreNode_ISPOUT_CROP:
                case eRawStoreNode_ISP1OUT:
                    tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_ISP_OUT;
                    break;
                case eRawStoreNode_RGBIR_IR_ONLY:
                    tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_RGBIR_IN;
                    break;
                case eRawStoreNode_EXT_WDMA_HDROUT:
                    if (IspMid_IsDspMode(pChData->eRunningMode))
                    {
                        pChData->nCtrlFlag = 0;
                        ISPMID_DBG("Disable 3A/IQ\n");
                    }
                    tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_HDROUT;
                    tIspExtWdmaAttr.eHdrOutDataMode = (pChData->tIspAttr.bIsEnableHdrPipe == 1) ? ISP_HDROUT_LEFTSHIFT4 : ISP_HDROUT_NO_SHIFT;
                    break;
                case eRawStoreNode_EXT_WDMA_BF_3DNR:
                    tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_BF_3DNR;
                    break;
                case eRawStoreNode_EXT_WDMA_BF_WDR:
                    tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_BF_WDR;
                    break;
                case eRawStoreNode_EXT_WDMA_BF_RGB2YUV:
                    tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_BF_RGB2YUV;
                    break;
                default:
                    tIspExtWdmaAttr.eExtWdmaPath = ISP_WDMA_ISP_OUT;
                    break;
            }

            bForceRiuEnable = 0;
            if (eNode == eRawStoreNode_ISP1OUT)
            {
                tIspExtWdmaAttr.bIsIsp1 = 1;
                bForceRiuEnable = 1;
            }
            else if (eNode == eRawStoreNode_ISPOUT)
            {
                bForceRiuEnable = (ptRawStoreCfg->ePixelFmt == eCameraPixelFormat_Bayer16BPP) ? 1 : 0;
            }

            pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
            if (g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF && !bForceRiuEnable)
            {
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);
                if (eNode == eRawStoreNode_ISPOUT)
                    DrvIspPollCmdqIrq(hIsp, 0x10, 1000000000);
                ret = DrvIspExtWdmaActConfig(hIsp, tIspExtWdmaAttr);
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
            else if (!g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF && !bForceRiuEnable)
            {
                ret = DrvIspExtWdmaActConfig(hIsp, tIspExtWdmaAttr);
            }
            else
            {
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
                ret = DrvIspExtWdmaActConfig(hIsp, tIspExtWdmaAttr);
                if (g_tIspMidHandler[nDevId].nCmdQBufMode)
                    CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
            break;
        }

        case eRawStoreNode_WDMA_PIPE:
        case eRawStoreNode_P0HEAD:
        case eRawStoreNode_P1HEAD:
            bForceRiuEnable = (ptRawStoreCfg->ePixelFmt == eCameraPixelFormat_Bayer16BPP) ? 1 : 0;
            ISPMID_DBG("ISP %d WDMA: W=%u , H=%u, Pitch=%u, Fmt=%d, BufAddr=0x%X\n", eNode, ptRawStoreCfg->nWidth, ptRawStoreCfg->nHeight, ptRawStoreCfg->nPitch[0], ptRawStoreCfg->ePixelFmt, ptRawStoreCfg->nPhysAddr[0]);
            ISPMID_DBG("CmdqBufMode = %d, pCmdqIF = %p\n", g_tIspMidHandler[nDevId].nCmdQBufMode, g_tIspMidHandler[nDevId].pCurMhalCmdQ);

            pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
            if (g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF && !bForceRiuEnable)
            {
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);
                ret = CameraIsp_RawStoreConfig(nDevId, eNode, ptRawStoreCfg);
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
            else if (!g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF && !bForceRiuEnable)
            {
                ret = CameraIsp_RawStoreConfig(nDevId, eNode, ptRawStoreCfg);
            }
            else
            {
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
                ret = CameraIsp_RawStoreConfig(nDevId, eNode, ptRawStoreCfg);
                if (g_tIspMidHandler[nDevId].nCmdQBufMode)
                    CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
            break;

        case eRawStoreNode_EXT_DMA_PATH0:
            if (IspMid_IsDspMode(pChData->eRunningMode))
            {
                ss_miu_addr_t nExtDmaMiuAddr = ptRawStoreCfg->nPhysAddr[0];
                u32 u32HwBufSizeAligned = ((DrvIspGetHwStatisticsBufferSize() + 15) / 16) * 16;
                void *pVirtAddr = CameraMemMap(nExtDmaMiuAddr, u32HwBufSizeAligned, 0);

                pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
                ISPMID_INFO(KERN_WARNING "[EXT DMA PATH0] MiuAddr=0x%llx, pVirtAddr = %p, Dma Size = 0x%x\n", nExtDmaMiuAddr, pVirtAddr, u32HwBufSizeAligned);
                ISPMID_INFO(KERN_WARNING "CmdqBufMode = %d, pCmdqIF = %p\n", g_tIspMidHandler[nDevId].nCmdQBufMode, g_tIspMidHandler[nDevId].pCurMhalCmdQ);

                if (!g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF)
                    DrvIspAssignHwStatisticsBuffer(hIsp, nExtDmaMiuAddr, pVirtAddr, u32HwBufSizeAligned, 0);
            }
            break;

        default:
            ISPMID_ERR("Camera raw store can't support this node. Node = %d\n", eNode);
            ret = -1;
            break;
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return ret;
}

int CameraRawStoreWaitDone(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode)
{
    int ret = 0;
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    IspMidChData_t *pChData = NULL;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    if (eNode != eRawStoreNode_ISP1OUT)
    {
        pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
        if (!hIsp || !pChData || !pChData->bChEnabled)
        {
            CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
            return -1;
        }
    }

    switch (eNode)
    {
        case eRawStoreNode_ISPOUT:
        case eRawStoreNode_RGBIR_IR_ONLY:
        case eRawStoreNode_EXT_WDMA_HDROUT:
        case eRawStoreNode_EXT_WDMA_BF_3DNR:
        case eRawStoreNode_EXT_WDMA_BF_WDR:
        case eRawStoreNode_EXT_WDMA_BF_RGB2YUV:
        case eRawStoreNode_WDMA_NONE:
            pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
            if (g_tIspMidHandler[nDevId].nCmdQBufMode && pCmdqIF)
            {
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);

                switch (eNode)
                {
                    case eRawStoreNode_ISPOUT:
                        DrvIspClrCmdqIrq(hIsp, 0x400);
                        CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE0);
                        DrvIspClrCmdqIrq(hIsp, 0x400);
                        CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_DMA420_DONE);
                        DrvIspClrCmdqIrq(hIsp, 0x4);
                        DrvIspMaskCmdqIrq(hIsp, 1, 0);
                        DrvIspExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 0);
                        break;
                    case eRawStoreNode_RGBIR_IR_ONLY:
                        CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE);
                        DrvIspClrCmdqIrq(hIsp, 0x1);
                        break;
                    case eRawStoreNode_EXT_WDMA_HDROUT:
                    case eRawStoreNode_EXT_WDMA_BF_3DNR:
                        DrvIspClrCmdqIrq(hIsp, 0x400);
                        CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE0);
                        DrvIspClrCmdqIrq(hIsp, 0x400);
                        break;
                    case eRawStoreNode_EXT_WDMA_BF_WDR:
                        DrvIspClrCmdqIrq(hIsp, 0x800);
                        CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE1);
                        DrvIspClrCmdqIrq(hIsp, 0x800);
                        break;
                    case eRawStoreNode_EXT_WDMA_BF_RGB2YUV:
                        DrvIspClrCmdqIrq(hIsp, 0x1000);
                        CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE2);
                        DrvIspClrCmdqIrq(hIsp, 0x1000);
                        break;
                    case eRawStoreNode_WDMA_NONE:
                        if (!(g_nIspSkipFuncFlag & 0x2))
                        {
                            DrvIspClrCmdqIrq(hIsp, 0x400);
                            CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE0);
                            DrvIspClrCmdqIrq(hIsp, 0x400);
                        }
                        break;
                    default:
                        ISPMID_ERR("Un-supported node: %d\n", eNode);
                        break;
                }

                if (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_MULTI)
                    DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0, ++g_tIspMidHandler[nDevId].nWdmaFenceID);

                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
            break;

        default:
            break;
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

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
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 11780);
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
        if (*(volatile int *)pIqBuf != nChecksum)
        {
            nRetFileSize = IspAlgoReadIqBinH(pIqBuf, nIqSize);
            nChecksum = cfg_InitBinInfo(*hnd, pIqBuf);
        }
    }

    if (*(volatile int *)pIqBuf != nChecksum)
    {
        nRetFileSize = IspAlgoReadIqBinH(pIqBuf, nIqSize);
        nChecksum = cfg_InitBinInfo(*hnd, pIqBuf);
    }

    if (pIqBuf && (nRetFileSize > 0) && (*(int *)pIqBuf == nChecksum))
    {
        CamOsMemRelease(pIqBuf);
        return 0;
    }

    ISPMID_ERR("%s, error!nRetFileSize = %d, checksum = 0x%x, *pIqBuf = 0x%x\n", __FUNCTION__, nRetFileSize, nChecksum, *(volatile int *)pIqBuf);

    if (pIqBuf)
        CamOsMemRelease(pIqBuf);

    return -1;
}

inline void CameraIspAlgo_UnloadIQFile(u32 nSensorId, void **hnd)
{
    if (!hnd)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 11842);
        return;
    }

    cfg_ReleaseDBGInfo((ISP_DBGBUF_HANDLE **)hnd);
}

int CameraCapture3AStatistic(u32 nDevId, u32 nCh, u32 u32BufType, void *pVirAddr)
{
    int ret = 0;
    unsigned int nCopySize = 0;
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    void *pAvgs;

    if (!pChData)
    {
        ISPMID_ERR("%s, nDevId = %d, data:NULL\n", __FUNCTION__, nDevId);
        return -1;
    }

    switch (u32BufType)
    {
        case 0:
            pAvgs = pChData->tRefStatisticsBuf.pAE0;
            nCopySize = 0x1000;
            if (pAvgs && pVirAddr)
                memcpy(pVirAddr, pAvgs, nCopySize);
            break;
        case 1:
            pAvgs = pChData->tRefStatisticsBuf.pAWB;
            nCopySize = 0x8700;
            if (pAvgs && pVirAddr)
                memcpy(pVirAddr, pAvgs, nCopySize);
            break;
        case 2:
            pAvgs = pChData->tRefStatisticsBuf.pHisto0;
            nCopySize = 0x200;
            if (pAvgs && pVirAddr)
                memcpy(pVirAddr, pAvgs, nCopySize);
            break;
        case 3:
            pAvgs = pChData->t3dnr_ref_buf[0].pVirt;
            nCopySize = pChData->t3dnr_ref_buf[0].nBufSize;
            if (pAvgs && pVirAddr)
                memcpy(pVirAddr, pAvgs, nCopySize);
            break;
        case 4:
            pAvgs = pChData->t3dnr_hist_buf[0].pVirt;
            nCopySize = pChData->t3dnr_hist_buf[0].nBufSize;
            if (pAvgs && pVirAddr)
                memcpy(pVirAddr, pAvgs, nCopySize);
            break;
        case 5:
            pAvgs = pChData->t3dnr_motion_buf[0].pVirt;
            nCopySize = pChData->t3dnr_motion_buf[0].nBufSize >> 1;
            if (pAvgs && pVirAddr)
                memcpy(pVirAddr, pAvgs, nCopySize);
            break;
        case 6:
            pAvgs = pChData->tIspWdrBuf.pVirt;
            nCopySize = pChData->tIspWdrBuf.nBufSize;
            if (pAvgs && pVirAddr)
                memcpy(pVirAddr, pAvgs, nCopySize);
            break;
        case 7:
            pAvgs = pChData->tIspWdrSmaBuf.pVirt;
            nCopySize = pChData->tIspWdrSmaBuf.nBufSize;
            if (pAvgs && pVirAddr)
                memcpy(pVirAddr, pAvgs, nCopySize);
            break;
        default:
            ISPMID_DBG("CameraCapture3AStatistic: Invalid type!!!!\n");
            break;
    }

    ISPMID_DBG("[%d][%d]CameraCapture3AStatistic: type=%d , BufAddr=%p, nCopySize = %d\n", nDevId, nCh, u32BufType, pVirAddr, nCopySize);

    return ret;
}

int CameraGetAeStats(u32 nDevId, int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    unsigned int nCopySize = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pAvgs || !pBlkX || !pBlkY)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    *pBlkX = pChData->tIspAttr.tAeWin.u2BlkNum_x;
    *pBlkY = pChData->tIspAttr.tAeWin.u2BlkNum_y;
    nCopySize = pChData->tIspAttr.tAeWin.u2BlkNum_x * pChData->tIspAttr.tAeWin.u2BlkNum_y * sizeof(MS_AE_AVGS);
    nCopySize = (nCopySize < nBufSize) ? nCopySize : nBufSize;

    if (!pChData->bChEnabled)
    {
        ISPMID_DBG("%s, NG\n", __FUNCTION__);
        return 0;
    }

    if (nAeWinSel == 0)
    {
        if (!pChData->tRefStatisticsBuf.pAE0)
        {
            return 0;
        }
        memcpy(pAvgs, pChData->tRefStatisticsBuf.pAE0, nCopySize);
    }
    else if (nAeWinSel == 1)
    {
        if (!pChData->tRefStatisticsBuf.pAE1)
        {
            return 0;
        }
        memcpy(pAvgs, pChData->tRefStatisticsBuf.pAE1, nCopySize);
    }
    else
    {
        return 0;
    }

    return nCopySize;
}

int CameraGetAwbStats(u32 nDevId, int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, u32 *pBlkX, u32 *pBlkY)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    unsigned int nCopySize = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pAvgs || !pBlkX || !pBlkY)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    *pBlkX = pChData->tIspAttr.tAwbWin.u2BlkNum_x;
    *pBlkY = pChData->tIspAttr.tAwbWin.u2BlkNum_y;

    if (pChData->bChEnabled)
    {
        nCopySize = pChData->tIspAttr.tAwbWin.u2BlkNum_x * pChData->tIspAttr.tAwbWin.u2BlkNum_y * sizeof(MS_AWB_AVGS);
        nCopySize = (nCopySize < nBufSize) ? nCopySize : nBufSize;

        if (nAwbSrcSel == 1)
        {
            if (pChData->tRefStatisticsBuf.pAWB_short_frame)
            {
                memcpy(pAvgs, pChData->tRefStatisticsBuf.pAWB_short_frame, nCopySize);
            }
        }
        else
        {
            if (pChData->tRefStatisticsBuf.pAWB)
            {
                memcpy(pAvgs, pChData->tRefStatisticsBuf.pAWB, nCopySize);
            }
        }
    }

    return nCopySize;
}

int CameraGetHistoStats(u32 nDevId, int nCh, int nHistoSel, unsigned int nBufSize, u16 *pHisto)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    unsigned int nCopySize = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pHisto)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if (!pChData->bChEnabled)
    {
        return 0;
    }

    nCopySize = (nBufSize < sizeof(ISP_HISTO_HW_STATISTICS_t)) ? nBufSize : sizeof(ISP_HISTO_HW_STATISTICS_t);

    if (nHistoSel == 0)
    {
        if (!pChData->tRefStatisticsBuf.pHisto0)
        {
            return 0;
        }
        memcpy(pHisto, pChData->tRefStatisticsBuf.pHisto0, nCopySize);
    }
    else if (nHistoSel == 1)
    {
        if (!pChData->tRefStatisticsBuf.pHisto1)
        {
            return 0;
        }
        memcpy(pHisto, pChData->tRefStatisticsBuf.pHisto0 + nCopySize, nCopySize);
    }
    else if (nHistoSel == 2)
    {
        if (!pChData->tRefStatisticsBuf.pHisto0_Short_Frame)
        {
            return 0;
        }
        if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        {
            memcpy(pHisto, pChData->tRefStatisticsBuf.pHisto0_Short_Frame, nCopySize);
        }
        else
        {
            memset(pHisto, 0, nCopySize);
        }
    }
    else
    {
        return 0;
    }

    return nCopySize;
}

int CameraGetAfStats(u32 nDevId, int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, u32 row_num)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    unsigned int nCopySize = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pAvgs)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if (pChData->bChEnabled && (row_num < 16) && pChData->tRefStatisticsBuf.pAF)
    {
        nCopySize = (nBufSize < sizeof(MS_CAM_AF_STATS_ONE_ROW)) ? nBufSize : sizeof(MS_CAM_AF_STATS_ONE_ROW);
        memcpy(pAvgs, pChData->tRefStatisticsBuf.pAF + nCopySize * row_num, nCopySize);
    }

    return nCopySize;
}

int CameraGetRgbIrHistoStats(u32 nDevId, int nCh, unsigned int nBufSize, u16 *pHisto)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    unsigned int nCopySize = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pHisto)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if (pChData->bChEnabled && (pChData->tIspAttr.eSnrRgbIrId != RGBIR_NONE) && pChData->tRefStatisticsBuf.pRGBIR)
    {
        nCopySize = (nBufSize < sizeof(ISP_RGBIR_HISTO_HW_STATISTICS_t)) ? nBufSize : sizeof(ISP_RGBIR_HISTO_HW_STATISTICS_t);
        memcpy(pHisto, pChData->tRefStatisticsBuf.pRGBIR, nCopySize);
    }

    return nCopySize;
}

int CameraGetVipHistoStats(u32 nDevId, int nCh, unsigned int nBufSize, u16 *pHisto)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    unsigned int nCopySize = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pHisto)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if (pChData->bChEnabled && pChData->tRefStatisticsBuf.pHistoVip)
    {
        nCopySize = (nBufSize < sizeof(ISP_VIP_HISTO_HW_STATISTICS_t)) ? nBufSize : sizeof(ISP_VIP_HISTO_HW_STATISTICS_t);
        memcpy(pHisto, pChData->tRefStatisticsBuf.pHistoVip, nCopySize);
    }

    return nCopySize;
}

int CameraSetAF_ROI_Mode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pROI_data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        pChData->tIspAttr.tAfWin.u16AfRoiMode = pROI_data->mode;
        pChData->tIspAttr.tAfWin.u16VerticalBlockNum = pROI_data->u32_vertical_block_number;

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfRoiMode(hIsp, pChData->tIspAttr.tAfWin.u16AfRoiMode, pChData->tIspAttr.tAfWin.u16VerticalBlockNum);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAF_ROI_Mode(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pROI_data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pROI_data && pChData)
    {
        pROI_data->mode = pChData->tIspAttr.tAfWin.u16AfRoiMode;
        pROI_data->u32_vertical_block_number = pChData->tIspAttr.tAfWin.u16VerticalBlockNum;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFBNR(u32 nDevId, int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        if (pChData->tIspAttr.u8AfSource != 0)
        {
            ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, AFSource:%u not support\n", __FUNCTION__, nDevId, nCh, pChData->tIspAttr.u8AfSource);
            return -1;
        }

        memcpy(&pChData->tIspAttr.tAfBNR, data, sizeof(IspAfBnr_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfBnr(hIsp, data);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFBNR(u32 nDevId, int nCh, void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData)
    {
        memcpy(data, &pChData->tIspAttr.tAfBNR, sizeof(IspAfBnr_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAF_YParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        pChData->tIspAttr.tAfYParam.r = pdata->r;
        pChData->tIspAttr.tAfYParam.g = pdata->g;
        pChData->tIspAttr.tAfYParam.b = pdata->b;

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfYParam(hIsp, pChData->tIspAttr.tAfYParam.r, pChData->tIspAttr.tAfYParam.g, pChData->tIspAttr.tAfYParam.b);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAF_YParam(u32 nDevId, int nCh, MS_CAM_AF_YPARAM *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData)
    {
        memcpy(pdata, &pChData->tIspAttr.tAfYParam, sizeof(MS_CAM_AF_YPARAM));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAF_Source(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    u8 Win_id;
    ISP_AF_WIN af_win;
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData && hIsp)
    {
        pChData->tIspAttr.u8AfSource = *pdata;

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            for (Win_id = 0; Win_id < 16; ++Win_id)
            {
                af_win.x_start = (pChData->tIspAttr.tAfWin.u32InWidth * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].x_start) >> 10;
                af_win.y_start = (pChData->tIspAttr.tAfWin.u32InHeight * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].y_start) >> 10;
                af_win.x_end = (pChData->tIspAttr.tAfWin.u32InWidth * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].x_end) >> 10;
                af_win.y_end = (pChData->tIspAttr.tAfWin.u32InHeight * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].y_end) >> 10;
                DrvIspSetAfWin(hIsp, &af_win, Win_id, pChData->tIspAttr.tAfWin.u32InWidth, pChData->tIspAttr.tAfWin.u32InHeight, pChData->tIspAttr.u8AfSource, pChData->tIspAttr.tAfGMode.gmode_en);
            }
            ret_val = DrvIspSetAfSource(hIsp, (u8 *)pdata);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAF_Source(u32 nDevId, int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData)
    {
        *pdata = pChData->tIspAttr.u8AfSource;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAE_Source(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData && hIsp)
    {
        pChData->tIspAttr.u8AeSource = *pdata;
        memset(&pChData->tIspAttr.tAeWinCropMax, 0, sizeof(RECT_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            CameraIspAlgo_3A_StatisticInit(pChData, &pChData->tIspAttr);
            ret_val = DrvIspSetAeSource(hIsp, (u8 *)pdata);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAE_Source(u32 nDevId, int nCh, MS_CAM_AE_SOURCE_e *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData)
    {
        *pdata = pChData->tIspAttr.u8AeSource;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAWB_Source(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_SE_LE_t *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData && hIsp)
    {
        if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        {
            pChData->eAwbSrcSelDefaultSe = pdata->eAwbSrcSE;
            pChData->eAwbSrcSelDefaultLe = pdata->eAwbSrcLE;
            pChData->tIspAttr.u8AwbSource = pdata->eAwbSrcLE;
            pChData->eAwbSrcSel = pChData->tIspAttr.u8AwbSource;
        }
        else
        {
            pChData->tIspAttr.u8AwbSource = pdata->eAwbSrcLE;
            pChData->eAwbSrcSel = pChData->tIspAttr.u8AwbSource;
            if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
            {
                ret_val = DrvIspSetAwbSource(hIsp, (u8 *)&pdata->eAwbSrcSE);
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAWB_Source(u32 nDevId, int nCh, MS_CAM_AWB_SOURCE_SE_LE_t *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData)
    {
        if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        {
            pdata->eAwbSrcSE = pChData->eAwbSrcSelDefaultSe;
            pdata->eAwbSrcLE = pChData->eAwbSrcSelDefaultLe;
        }
        else
        {
            pdata->eAwbSrcSE = pChData->eAwbSrcSel;
            pdata->eAwbSrcLE = pChData->eAwbSrcSel;
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata)
{
    u8 Win_id;
    ISP_AF_WIN af_win;
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        for (Win_id = 0; Win_id < 16; ++Win_id)
        {
            memcpy(&pChData->tIspAttr.tAfWin.AfSubWin[Win_id], &pdata->stParaAPI[Win_id], sizeof(IspAfSubWin_t));

            if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
            {
                af_win.x_start = (pChData->tIspAttr.tAfWin.u32InWidth * pdata->stParaAPI[Win_id].start_x) >> 10;
                af_win.y_start = (pChData->tIspAttr.tAfWin.u32InHeight * pdata->stParaAPI[Win_id].start_y) >> 10;
                af_win.x_end = (pChData->tIspAttr.tAfWin.u32InWidth * pdata->stParaAPI[Win_id].end_x) >> 10;
                af_win.y_end = (pChData->tIspAttr.tAfWin.u32InHeight * pdata->stParaAPI[Win_id].end_y) >> 10;
                ret_val = DrvIspSetAfWin(hIsp, &af_win, Win_id, pChData->tIspAttr.tAfWin.u32InWidth, pChData->tIspAttr.tAfWin.u32InHeight, pChData->tIspAttr.u8AfSource, pChData->tIspAttr.tAfGMode.gmode_en);
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFWindow(u32 nDevId, int nCh, MS_CAM_AF_WINDOW_TYPE_t *pdata)
{
    u8 Win_id;
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData && pChData->tSrInfo.nWidth && pChData->tSrInfo.nHeight)
    {
        for (Win_id = 0; Win_id < 16; ++Win_id)
        {
            memcpy(&pdata->stParaAPI[Win_id], &pChData->tIspAttr.tAfWin.AfSubWin[Win_id], sizeof(MS_CAM_AF_WIN));
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAfWinPixelCount(u32 nDevId, int nCh, MS_CAM_AF_WIN_PX_CNT_TYPE_t *pdata)
{
    MS_CAM_AF_WIN_PX_CNT_ONE_ROW *pAFWinPxCntOneRow;
    u8 Win_id;
    u8 Row_id;
    u32 u32AfXStart;
    u32 u32AfXEnd;
    u32 u32AfYStart;
    u32 u32AfYEnd;
    u8 u8Src1Subsample;
    u8 u8Src2Subsample;
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pdata && pChData && pChData->tSrInfo.nWidth && pChData->tSrInfo.nHeight)
    {
        u8Src1Subsample = pChData->tIspAttr.tAfPeakMode.iir1_en ? (pChData->tIspAttr.tAfPeakMode.subsample + 1) : 1;
        u8Src2Subsample = pChData->tIspAttr.tAfPeakMode.iir2_en ? (pChData->tIspAttr.tAfPeakMode.subsample + 1) : 1;

        if (pChData->tIspAttr.tAfWin.u16AfRoiMode == MS_AF_ROI_MODE_NORMAL)
        {
            pAFWinPxCntOneRow = &pdata->win_px_cnt[0];

            for (Win_id = 0; Win_id < 16; ++Win_id)
            {
                u32AfXStart = (pChData->tIspAttr.tAfWin.u32InWidth * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].x_start) >> 10;
                u32AfXEnd = (pChData->tIspAttr.tAfWin.u32InWidth * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].x_end) >> 10;
                u32AfYStart = (pChData->tIspAttr.tAfWin.u32InHeight * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].y_start) >> 10;
                u32AfYEnd = (pChData->tIspAttr.tAfWin.u32InHeight * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].y_end) >> 10;

                if ((pChData->tIspAttr.u8AfSource != 0) && (pChData->tIspAttr.tAfGMode.gmode_en == 1))
                {
                    u32AfXEnd = u32AfXEnd - 1;
                }
                else if ((pChData->tIspAttr.u8AfSource != 0) && (pChData->tIspAttr.tAfGMode.gmode_en == 0))
                {
                    u32AfXStart = (u32AfXStart >> 2) << 1;
                    u32AfXEnd = ((u32AfXEnd >> 2) << 1) - 1;
                }
                else
                {
                    u32AfXStart = ((u32AfXStart + 3) >> 2) << 1;
                    u32AfXEnd = (((u32AfXEnd + 3) >> 2) << 1) - 3;
                    u32AfYStart = ((u32AfYStart + 3) >> 2) << 1;
                    u32AfYEnd = ((u32AfYEnd + 3) >> 2) << 1;
                }
                u32AfYEnd = u32AfYEnd - 2;

                if (u32AfXEnd == 0)
                {
                    u32AfXEnd = 1;
                }
                if (u32AfYEnd == 0)
                {
                    u32AfYEnd = 1;
                }

                pAFWinPxCntOneRow->u32Src1Cnt[Win_id] = (u32AfXEnd / u8Src1Subsample - (u32AfXStart + u8Src1Subsample - 1) / u8Src1Subsample) * (u32AfYEnd - u32AfYStart);
                pAFWinPxCntOneRow->u32Src2Cnt[Win_id] = (u32AfXEnd / u8Src2Subsample - (u32AfXStart + u8Src2Subsample - 1) / u8Src2Subsample) * (u32AfYEnd - u32AfYStart);
            }
        }
        else if (pChData->tIspAttr.tAfWin.u16AfRoiMode == MS_AF_ROI_MODE_MATRIX)
        {
            for (Row_id = 0; Row_id < pChData->tIspAttr.tAfWin.u16VerticalBlockNum; ++Row_id)
            {
                pAFWinPxCntOneRow = &pdata->win_px_cnt[Row_id];

                for (Win_id = 0; Win_id < 16; ++Win_id)
                {
                    u32AfXStart = (pChData->tIspAttr.tAfWin.u32InWidth * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].x_start) >> 10;
                    u32AfXEnd = (pChData->tIspAttr.tAfWin.u32InWidth * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].x_end) >> 10;
                    u32AfYStart = (pChData->tIspAttr.tAfWin.u32InHeight * pChData->tIspAttr.tAfWin.AfSubWin[Row_id].y_start) >> 10;
                    u32AfYEnd = (pChData->tIspAttr.tAfWin.u32InHeight * pChData->tIspAttr.tAfWin.AfSubWin[Row_id].y_end) >> 10;

                    if ((pChData->tIspAttr.u8AfSource != 0) && (pChData->tIspAttr.tAfGMode.gmode_en == 1))
                    {
                        u32AfXEnd = u32AfXEnd - 1;
                    }
                    else if ((pChData->tIspAttr.u8AfSource != 0) && (pChData->tIspAttr.tAfGMode.gmode_en == 0))
                    {
                        u32AfXStart = (u32AfXStart >> 2) << 1;
                        u32AfXEnd = ((u32AfXEnd >> 2) << 1) - 1;
                    }
                    else
                    {
                        u32AfXStart = ((u32AfXStart + 3) >> 2) << 1;
                        u32AfXEnd = (((u32AfXEnd + 3) >> 2) << 1) - 3;
                        u32AfYStart = ((u32AfYStart + 3) >> 2) << 1;
                        u32AfYEnd = ((u32AfYEnd + 3) >> 2) << 1;
                    }
                    u32AfYEnd = u32AfYEnd - 2;

                    if (u32AfXEnd == 0)
                    {
                        u32AfXEnd = 1;
                    }
                    if (u32AfYEnd == 0)
                    {
                        u32AfYEnd = 1;
                    }

                    pAFWinPxCntOneRow->u32Src1Cnt[Win_id] = (u32AfXEnd / u8Src1Subsample - (u32AfXStart + u8Src1Subsample - 1) / u8Src1Subsample) * (u32AfYEnd - u32AfYStart);
                    pAFWinPxCntOneRow->u32Src2Cnt[Win_id] = (u32AfXEnd / u8Src2Subsample - (u32AfXStart + u8Src2Subsample - 1) / u8Src2Subsample) * (u32AfYEnd - u32AfYStart);
                }
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pAFFilterAttr && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        memcpy(&pChData->tIspAttr.tAfFilterAttr, pAFFilterAttr, sizeof(IspAfFilterAttr_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfFilterAttr(hIsp, &pChData->tIspAttr.tAfFilterAttr);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFFilterAttr(u32 nDevId, int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pAFFilterAttr && pChData)
    {
        memcpy(pAFFilterAttr, &pChData->tIspAttr.tAfFilterAttr, sizeof(IspAfFilterAttr_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFFilterSq(u32 nDevId, int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        memcpy(&pChData->tIspAttr.tAfFilterSq, data, sizeof(IspAfFilterSq_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfFilterSq(hIsp, data);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFFilterSq(u32 nDevId, int nCh, void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData)
    {
        memcpy(data, &pChData->tIspAttr.tAfFilterSq, sizeof(IspAfFilterSq_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFPreFilter(u32 nDevId, int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        memcpy(&pChData->tIspAttr.tAfPreFilter, data, sizeof(IspAfPreFilter_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfPreFilter(hIsp, data);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFPreFilter(u32 nDevId, int nCh, void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData)
    {
        memcpy(data, &pChData->tIspAttr.tAfPreFilter, sizeof(IspAfPreFilter_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFFirFilter(u32 nDevId, int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        memcpy(&pChData->tIspAttr.tAfFirFilter, data, sizeof(IspAfFirFilter_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfFirFilter(hIsp, data);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFFirFilter(u32 nDevId, int nCh, void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData)
    {
        memcpy(data, &pChData->tIspAttr.tAfFirFilter, sizeof(IspAfFirFilter_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFYMap(u32 nDevId, int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        memcpy(&pChData->tIspAttr.tAfYMap, data, sizeof(IspAfYMap_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfYMap(hIsp, data);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFYMap(u32 nDevId, int nCh, void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData)
    {
        memcpy(data, &pChData->tIspAttr.tAfYMap, sizeof(IspAfYMap_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFLdg(u32 nDevId, int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        memcpy(&pChData->tIspAttr.tAfLdg, data, sizeof(IspAfLdg_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfLdg(hIsp, data);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFLdg(u32 nDevId, int nCh, void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData)
    {
        memcpy(data, &pChData->tIspAttr.tAfLdg, sizeof(IspAfLdg_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFPeakMode(u32 nDevId, int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        memcpy(&pChData->tIspAttr.tAfPeakMode, data, sizeof(IspAfPeakMode_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAfPeakMode(hIsp, data);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFPeakMode(u32 nDevId, int nCh, void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData)
    {
        memcpy(data, &pChData->tIspAttr.tAfPeakMode, sizeof(IspAfPeakMode_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAFGMode(u32 nDevId, int nCh, const void *data)
{
    u8 Win_id;
    ISP_AF_WIN af_win;
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x20)
        {
            return ret_val;
        }

        if (pChData->tIspAttr.u8AfSource == 0)
        {
            ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, AFSource:%u not support\n", __FUNCTION__, nDevId, nCh, pChData->tIspAttr.u8AfSource);
            return -1;
        }

        memcpy(&pChData->tIspAttr.tAfGMode, data, sizeof(IspAfGMode_t));

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            for (Win_id = 0; Win_id < 16; ++Win_id)
            {
                af_win.x_start = (pChData->tIspAttr.tAfWin.u32InWidth * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].x_start) >> 10;
                af_win.y_start = (pChData->tIspAttr.tAfWin.u32InHeight * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].y_start) >> 10;
                af_win.x_end = (pChData->tIspAttr.tAfWin.u32InWidth * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].x_end) >> 10;
                af_win.y_end = (pChData->tIspAttr.tAfWin.u32InHeight * pChData->tIspAttr.tAfWin.AfSubWin[Win_id].y_end) >> 10;
                DrvIspSetAfWin(hIsp, &af_win, Win_id, pChData->tIspAttr.tAfWin.u32InWidth, pChData->tIspAttr.tAfWin.u32InHeight, pChData->tIspAttr.u8AfSource, pChData->tIspAttr.tAfGMode.gmode_en);
            }
            ret_val = DrvIspSetAfGMode(hIsp, data);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAFGMode(u32 nDevId, int nCh, void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && data && pChData)
    {
        memcpy(data, &pChData->tIspAttr.tAfGMode, sizeof(IspAfGMode_t));
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAeInitStatus(u32 nDevId, int nCh, CusAeInitParam_t *pStatus)
{
    IspMidChData_t *pChData = NULL;
    SensorShutterInfo_t ShutterInfo, ShutterHdrShortInfo;
    u32 GainMinInfo, GainMaxInfo;
    u32 GainHdrShortMinInfo, GainHdrShortMaxInfo;
    unsigned int nVifCh = 0;
    u32 nSensorPlaneMode = 0;
    u32 ulSensorFPS = 30000;
    u8 SensorExist = 0;

    pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pStatus)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if (IspMid_IsSensorBindExist(pChData->nSensorID) == 1)
    {
        SensorExist = 1;
        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

        if (DrvSensorGetPlaneMode(pChData->nSensorID, &nSensorPlaneMode))
        {
            nSensorPlaneMode = 0;
        }

        if (nSensorPlaneMode)
        {
            if (DrvSensorGetShutterInfo(nVifCh, &ShutterHdrShortInfo))
            {
                return -1;
            }
            if (DrvSensorGetAEMinMaxGain(nVifCh, &GainHdrShortMinInfo, &GainHdrShortMaxInfo))
            {
                return -1;
            }
            if (DrvSensorGetShutterInfo(nVifCh + DrvIspVifGetHdrChOffset(), &ShutterInfo))
            {
                memcpy(&ShutterInfo, &ShutterHdrShortInfo, sizeof(SensorShutterInfo_t));
            }
            if (DrvSensorGetAEMinMaxGain(nVifCh + DrvIspVifGetHdrChOffset(), &GainMinInfo, &GainMaxInfo))
            {
                GainMinInfo = GainHdrShortMinInfo;
                GainMaxInfo = GainHdrShortMaxInfo;
            }
        }
        else
        {
            if (DrvSensorGetShutterInfo(nVifCh, &ShutterInfo))
            {
                return -1;
            }
            if (DrvSensorGetAEMinMaxGain(nVifCh, &GainMinInfo, &GainMaxInfo))
            {
                return -1;
            }
            memcpy(&ShutterHdrShortInfo, &ShutterInfo, sizeof(SensorShutterInfo_t));
            GainHdrShortMinInfo = GainMinInfo;
            GainHdrShortMaxInfo = GainMaxInfo;
        }

        if (DrvSensorGetFPS(pChData->nSensorID, &ulSensorFPS))
        {
            ISPMID_DBG("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
            ISPMID_DBG("%s, line:%d DrvSensorGetFPS error (Channel, SensorPadID) = (%d, %d)!\n", __FUNCTION__, 13134, nVifCh, pChData->nSensorID);
            return -1;
        }
    }

    memset(pStatus, 0, sizeof(CusAeInitParam_t));
    pStatus->Size = sizeof(CusAeInitParam_t);
    pStatus->shutter = 300;

    if (SensorExist)
    {
        if (nSensorPlaneMode)
        {
            DrvSensorGetUs(nVifCh + DrvIspVifGetHdrChOffset(), &pStatus->shutter);
            DrvSensorGetGain(nVifCh + DrvIspVifGetHdrChOffset(), &pStatus->sensor_gain);
        }
        else
        {
            DrvSensorGetUs(nVifCh, &pStatus->shutter);
            DrvSensorGetGain(nVifCh, &pStatus->sensor_gain);
        }
        pStatus->shutter_step = ShutterInfo.step;
        pStatus->shutter_min = ShutterInfo.min / 1000;
        pStatus->shutter_max = ShutterInfo.max / 1000;
        pStatus->sensor_gain_min = GainMinInfo;
        pStatus->sensor_gain_max = GainMaxInfo;
        pStatus->shutterHDRShort_step = ShutterHdrShortInfo.step;
        pStatus->shutterHDRShort_min = ShutterHdrShortInfo.min / 1000;
        pStatus->shutterHDRShort_max = ShutterHdrShortInfo.max / 1000;
        pStatus->sensor_gainHDRShort_min = GainHdrShortMinInfo;
        pStatus->sensor_gainHDRShort_max = GainHdrShortMaxInfo;
    }
    else
    {
        ISPMID_ERR("\n%s, Sensor is not exist!!!!!! \n", __FUNCTION__);
        pStatus->shutter_step = 14814;
        pStatus->shutter_min = 29628;
        pStatus->shutter_max = 333333333;
        pStatus->sensor_gain = 1024;
        pStatus->sensor_gain_min = 1024;
        pStatus->sensor_gain_max = 1024 * 177;
        pStatus->shutterHDRShort_step = 0;
        pStatus->shutterHDRShort_min = 0;
        pStatus->shutterHDRShort_max = 0;
        pStatus->sensor_gainHDRShort_min = 0;
        pStatus->sensor_gainHDRShort_max = 0;
    }

    pStatus->isp_gain = 1024;
    pStatus->isp_gain_max = 0x3FFF;
    pStatus->FNx10 = 18;
    pStatus->fps = ulSensorFPS;
    pStatus->AvgBlkX = 32;
    pStatus->AvgBlkY = 32;
    pStatus->u32SensorDelayValidStatsFrame = _IspGetDelayValidStatsFrame(pChData);

    return 0;
}

int CameraGetAeCurStatus(u32 nDevId, int nCh, CusAEInfo_t *pStatus)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    u32 u32Fps = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pStatus)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if (pChData->nCtrlFlag & 0x10)
    {
        pStatus->hist1 = NULL;
        pStatus->hist2 = NULL;
        pStatus->avgs = NULL;
        pStatus->AvgBlkX = pChData->tIspAttr.tAeWin.u2BlkNum_x;
        pStatus->AvgBlkY = pChData->tIspAttr.tAeWin.u2BlkNum_y;
        pStatus->Shutter = pChData->tAe.tAeOutput.Shutter;
        pStatus->SensorGain = pChData->tAe.tAeOutput.SensorGain;
        pStatus->IspGain = pChData->tAe.tAeOutput.IspGain;
        pStatus->ShutterHDRShort = pChData->tAe.tAeOutput.ShutterHDR;
        pStatus->SensorGainHDRShort = pChData->tAe.tAeOutput.SensorGainHDR;
        pStatus->IspGainHDRShort = pChData->tAe.tAeOutput.IspGainHDR;
        pStatus->PreAvgY = pChData->tAe.tAeOutput.AvgYx10;
        pStatus->FNx10 = pChData->tAe.tAeOutput.FNx10;

        if (IspMid_IsSensorBindExist(pChData->nSensorID) == 1)
        {
            if (DrvSensorGetFPS(pChData->nSensorID, &u32Fps))
            {
                ISPMID_DBG("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
                ISPMID_DBG("%s, line:%d DrvSensorGetFPS error (Channel, SensorPadID) = (%d, %d)!\n", __FUNCTION__, 13246, nCh, pChData->nSensorID);
                return -1;
            }
            pStatus->CurFPS = u32Fps;
        }

        CameraIspAlgo_GetAeHdrModeBySensorGainShutter(pChData->tSrInfo.nAEGainCtrlNum, pChData->tSrInfo.nAEShutterCtrlNum, pChData->eRunningMode, &pStatus->HDRCtlMode);
        pStatus->PreWeightY = pChData->tAe.tAeOutput.CurYx10;
        pStatus->nChGroupID = 0;
        pStatus->nChSync3AType = 0;
        pStatus->nGroupSyncChNum = 0;
    }

    return 0;
}

int CameraSetAeParam(u32 nDevId, int nCh, CusAEResult_t *pInput)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    AeOutput_t *pAe = NULL;
    unsigned int nVifCh = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pInput)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    pAe = &pChData->tAe.tAeOutput;

    if ((pChData->nCtrlFlag & 0x10) && (pChData->nFlagCus3A & 0x2))
    {
        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);
        pAe->Change = pInput->Change;

        if (pInput->Change)
        {
            if (IspMid_IsSensorBindExist(pChData->nSensorID) == 1)
            {
                pAe->Shutter = pInput->Shutter;
                pAe->SensorGain = pInput->SensorGain;
                pAe->ShutterHDR = pInput->ShutterHdrShort;
                pAe->SensorGainHDR = pInput->SensorGainHdrShort;
            }
            pAe->IspGain = pInput->IspGain;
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

            if (IspMid_IsSensorBindExist(pChData->nSensorID) == 1)
            {
                CameraIsp_SensorShutterGainCompensation(nVifCh, pChData);
            }
        }

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME)
        {
            if (!pChData->bInject3AEn)
            {
                CameraIspAlgo_IQProcFrame(nCh, pChData, 1, 0);
            }
        }
        else
        {
            CameraIspAlgo_SetAeParamRealtime(nCh, pChData);
        }
    }

    return 0;
}

int CameraGetAwbCurStatus(u32 nDevId, int nCh, CusAWBInfo_t *pStatus)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    AwbOutput_t *pAwb = NULL;
    AeOutput_t *pAe = NULL;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pStatus)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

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
    {
        pStatus->HDRMode = 1;
    }
    else
    {
        pStatus->HDRMode = 0;
    }
    pStatus->nChGroupID = 0;
    pStatus->nChSync3AType = 0;
    pStatus->nGroupSyncChNum = 0;

    return 0;
}

int CameraSetAwbParam(u32 nDevId, int nCh, CusAwbOutput_t *pParam)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    AwbOutput_t *pAwb = NULL;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pParam)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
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

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME)
        {
            if (pChData->bInject3AEn == 1)
            {
                CameraIspAlgo_IQProcFrame(nCh, pChData, 1, 0);
            }
        }
        else
        {
            CameraIspAlgo_IQProcRealtime(nCh, pChData);
        }
    }

    return 0;
}

int CameraSetAeWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !hIsp)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if ((nBlkNumX != 32) || (nBlkNumY != 32))
    {
        ISPMID_ERR("[%s] error!AE block number must be 32x32. New is (%d, %d)\n", __FUNCTION__, nBlkNumX, nBlkNumY);
        return -1;
    }

    if (g_Cus3ABypassMode[nDevId][nCh] & 0x8)
    {
        return ret_val;
    }

    pChData->tIspAttr.tAeWin.u2BlkNum_x = nBlkNumX;
    pChData->tIspAttr.tAeWin.u2BlkNum_y = nBlkNumY;

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
    {
        ret_val = DrvIspSetAeWin(hIsp, &pChData->tIspAttr.tAeWin, &pChData->tIspAttr.tAeWinCrop, &pChData->tIspAttr.tAeWinCropMax);
    }

    return ret_val;
}

int CameraSetAeWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;
    u16 u16OldBlkSizeX, u16OldBlkSizeY;
    RECT_t tOldAeWinCrop;

    if (!pChData || !pChData->bChEnabled || !hIsp)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if (g_Cus3ABypassMode[nDevId][nCh] & 0x8)
    {
        return ret_val;
    }

    u16OldBlkSizeX = pChData->tIspAttr.tAeWin.u2BlkSize_x;
    u16OldBlkSizeY = pChData->tIspAttr.tAeWin.u2BlkSize_y;
    memcpy(&tOldAeWinCrop, &pChData->tIspAttr.tAeWinCrop, sizeof(RECT_t));

    pChData->tIspAttr.tAeWin.u2BlkSize_x = 0;
    pChData->tIspAttr.tAeWin.u2BlkSize_y = 0;
    pChData->tIspAttr.tAeWinCrop.x = (pstRect->x * pChData->tIspAttr.u16InWidth) >> 10;
    pChData->tIspAttr.tAeWinCrop.y = (pstRect->y * pChData->tIspAttr.u16InHeight) >> 10;
    pChData->tIspAttr.tAeWinCrop.w = (pstRect->w * pChData->tIspAttr.u16InWidth) >> 10;
    pChData->tIspAttr.tAeWinCrop.h = (pstRect->h * pChData->tIspAttr.u16InHeight) >> 10;

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
    {
        ret_val = DrvIspSetAeWin(hIsp, &pChData->tIspAttr.tAeWin, &pChData->tIspAttr.tAeWinCrop, &pChData->tIspAttr.tAeWinCropMax);
        if (ret_val == -1)
        {
            pChData->tIspAttr.tAeWin.u2BlkSize_x = u16OldBlkSizeX;
            pChData->tIspAttr.tAeWin.u2BlkSize_y = u16OldBlkSizeY;
            memcpy(&pChData->tIspAttr.tAeWinCrop, &tOldAeWinCrop, sizeof(RECT_t));
        }
    }

    return ret_val;
}

int CameraSetAwbWinBlock(u32 nDevId, int nCh, u32 nBlkNumX, u32 nBlkNumY, u8 acc_enh_ratio)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x10)
        {
            return ret_val;
        }

        pChData->tIspAttr.tAwbWin.u2BlkVaild_x = (nBlkNumX == 0) ? 4 : nBlkNumX;
        pChData->tIspAttr.tAwbWin.u2BlkVaild_y = (nBlkNumY == 0) ? 2 : nBlkNumY;
        pChData->tIspAttr.tAwbWin.AccEnhanceRatio = acc_enh_ratio;

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetAwbWin(hIsp, (ISP_AWB_WIN *)&pChData->tIspAttr.tAwbWin, &pChData->tIspAttr.tAwbWinCrop, &pChData->tIspAttr.tAwbWinCropMax);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetAwbWinBlockRange(u32 nDevId, int nCh, RECT_t *pstRect)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;
    RECT_t tOldAwbWinCrop;

    if (!pChData || !pChData->bChEnabled || !hIsp)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    if (g_Cus3ABypassMode[nDevId][nCh] & 0x10)
    {
        return ret_val;
    }

    memcpy(&tOldAwbWinCrop, &pChData->tIspAttr.tAwbWinCrop, sizeof(RECT_t));

    pChData->tIspAttr.tAwbWinCrop.x = (pstRect->x * pChData->tIspAttr.u16InWidth) >> 10;
    pChData->tIspAttr.tAwbWinCrop.y = (pstRect->y * pChData->tIspAttr.u16InHeight) >> 10;
    pChData->tIspAttr.tAwbWinCrop.w = (pstRect->w * pChData->tIspAttr.u16InWidth) >> 10;
    pChData->tIspAttr.tAwbWinCrop.h = (pstRect->h * pChData->tIspAttr.u16InHeight) >> 10;

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
    {
        ret_val = DrvIspSetAwbWin(hIsp, (ISP_AWB_WIN *)&pChData->tIspAttr.tAwbWin, &pChData->tIspAttr.tAwbWinCrop, &pChData->tIspAttr.tAwbWinCropMax);
        if (ret_val == -1)
        {
            memcpy(&pChData->tIspAttr.tAwbWinCrop, &tOldAwbWinCrop, sizeof(RECT_t));
        }
    }

    return ret_val;
}

int CameraGetAwbWinBlock(u32 nDevId, int nCh, u32 *pnBlkNumX, u32 *pnBlkNumY, u8 *pacc_enh_ratio)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pChData && hIsp && pnBlkNumX && pnBlkNumY && pacc_enh_ratio)
    {
        *pnBlkNumX = pChData->tIspAttr.tAwbWin.u2BlkNum_x;
        *pnBlkNumY = pChData->tIspAttr.tAwbWin.u2BlkNum_y;
        *pacc_enh_ratio = pChData->tIspAttr.tAwbWin.AccEnhanceRatio;
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraSetHistoWins(u32 nDevId, int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    ISP_HISTO_WIN isp_histo_win;
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pHistoWin && pChData && hIsp)
    {
        if (g_Cus3ABypassMode[nDevId][nCh] & 0x8)
        {
            return ret_val;
        }

        isp_histo_win.u2Stawin_x_offset = pHistoWin->u2Stawin_x_offset;
        isp_histo_win.u2Stawin_x_size = pHistoWin->u2Stawin_x_size;
        isp_histo_win.u2Stawin_y_offset = pHistoWin->u2Stawin_y_offset;
        isp_histo_win.u2Stawin_y_size = pHistoWin->u2Stawin_y_size;

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
        {
            ret_val = DrvIspSetHistoWins(hIsp, &isp_histo_win, pHistoWin->u2WinIdx);
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetHistoWins(u32 nDevId, int nCh, MS_CAM_AE_HIST_WIN *pHistoWin)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    ISP_HISTO_WIN isp_histo_win = {0};
    int ret_val = 0;

    if ((nCh < ISP_MAX_CHANNEL) && pHistoWin && pChData && hIsp)
    {
        ret_val = DrvIspGetHistoWins(hIsp, &isp_histo_win, pHistoWin->u2WinIdx);
        if (ret_val == 0)
        {
            pHistoWin->u2Stawin_x_offset = isp_histo_win.u2Stawin_x_offset;
            pHistoWin->u2Stawin_x_size = isp_histo_win.u2Stawin_x_size;
            pHistoWin->u2Stawin_y_offset = isp_histo_win.u2Stawin_y_offset;
            pHistoWin->u2Stawin_y_size = isp_histo_win.u2Stawin_y_size;
        }
        else
        {
            pHistoWin->u2Stawin_x_offset = 0;
            pHistoWin->u2Stawin_x_size = 0;
            pHistoWin->u2Stawin_y_offset = 0;
            pHistoWin->u2Stawin_y_size = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        ret_val = -1;
    }

    return ret_val;
}

int CameraGetAfCurStatus(u32 nDevId, int nCh, CusAFInfo_t *pStatus)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    unsigned int nVifCh;
    u32 nCurPos = 0, nMaxPos = 0, nMinPos = 0;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pStatus)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    if (DrvVcmGetCurPos(nVifCh, &nCurPos) < 0)
    {
        return -1;
    }
    if (DrvVcmGetMinMaxPos(nVifCh, &nMinPos, &nMaxPos) < 0)
    {
        return -1;
    }

    pStatus->CurPos = nCurPos;
    pStatus->MinPos = nMinPos;
    pStatus->MaxPos = nMaxPos;

    return 0;
}

int CameraSetAfParam(u32 nDevId, int nCh, CusAfResult_t *pInput)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    unsigned int nVifCh;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pInput)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    if ((pChData->nFlagCus3A & 0x10) && pInput->Change)
    {
        DrvVcmSetPos(nVifCh, pInput->NextPos);
    }

    return 0;
}

int CameraGetInputSize(u32 nDevId, int nCh, MS_CAM_AE_AWB_CROP_SIZE *pSize)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !pSize)
    {
        ISPMID_ERR("[%s] Fail, nDevId = %u, nCh = %u, pChData:%p\n", __FUNCTION__, nDevId, nCh, pChData);
        return -1;
    }

    pSize->u2CropW = pChData->tIspAttr.u16IQWidth;
    pSize->u2CropH = pChData->tIspAttr.u16IQHeight;

    return 0;
}

int CameraIsp_EnableChannel3A(u32 nDevId, unsigned int nSerialCh, u32 nFlagCus3A)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];

    if (nSerialCh >= ISP_MAX_CHANNEL)
    {
        ISPMID_ERR("%s, ch:%u out-of-range!\n", __FUNCTION__, nSerialCh);
        return -1;
    }

    if (!pChData)
    {
        ISPMID_INFO(KERN_WARNING "Cus3A Ch:[%u], data:%p\n", nSerialCh, pChData);
        return 0;
    }

    if ((nFlagCus3A & 0x2) && !(g_Cus3ABypassMode[nDevId][nSerialCh] & 0x1) && (pChData->nCtrlFlag & 0x10))
    {
        pChData->nFlagCus3A |= 0x2;
    }
    else
    {
        pChData->nFlagCus3A &= ~0x2;
    }

    if ((nFlagCus3A & 0x8) && !(g_Cus3ABypassMode[nDevId][nSerialCh] & 0x2) && (pChData->nCtrlFlag & 0x20))
    {
        pChData->nFlagCus3A |= 0x8;
    }
    else
    {
        pChData->nFlagCus3A &= ~0x8;
    }

    if ((nFlagCus3A & 0x10) && !(g_Cus3ABypassMode[nDevId][nSerialCh] & 0x4) && (pChData->nCtrlFlag & 0x40))
    {
        pChData->nFlagCus3A |= 0x10;
    }
    else
    {
        pChData->nFlagCus3A &= ~0x10;
    }

    CameraIsp_3A_FrameCntInit(pChData, nSerialCh);

    return 0;
}

int CameraIsp_EnableCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn)
{
    if (nSerialCh >= ISP_MAX_CHANNEL)
    {
        ISPMID_ERR("%s, ch:%u out-of-range!\n", __FUNCTION__, nSerialCh);
        return -1;
    }

    if (pEn && pEn->bAE && !(g_Cus3ABypassMode[nDevId][nSerialCh] & 0x1))
    {
        g_tIspMidHandler[nDevId].nFlagCus3A[nSerialCh] |= 0x2;
    }
    else
    {
        g_tIspMidHandler[nDevId].nFlagCus3A[nSerialCh] &= ~0x2;
    }

    if (pEn && pEn->bAWB && !(g_Cus3ABypassMode[nDevId][nSerialCh] & 0x2))
    {
        g_tIspMidHandler[nDevId].nFlagCus3A[nSerialCh] |= 0x8;
    }
    else
    {
        g_tIspMidHandler[nDevId].nFlagCus3A[nSerialCh] &= ~0x8;
    }

    if (pEn && pEn->bAF && !(g_Cus3ABypassMode[nDevId][nSerialCh] & 0x4))
    {
        g_tIspMidHandler[nDevId].nFlagCus3A[nSerialCh] |= 0x10;
    }
    else
    {
        g_tIspMidHandler[nDevId].nFlagCus3A[nSerialCh] &= ~0x10;
    }

    CameraIsp_EnableChannel3A(nDevId, nSerialCh, g_tIspMidHandler[nDevId].nFlagCus3A[nSerialCh]);

    if (pEn)
    {
        ISPMID_INFO(KERN_WARNING "[%d][%d] AE=%d, AWB=%d, AF=%d, nFlagCus3A = 0x%02X\n", nDevId, nSerialCh, pEn->bAE, pEn->bAWB, pEn->bAF, g_tIspMidHandler[nDevId].nFlagCus3A[nSerialCh]);
    }

    return 0;
}

inline int CameraIsp_GetStatusCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];

    if ((nSerialCh >= ISP_MAX_CHANNEL) || !pChData)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nSerialCh);
        return -1;
    }

    if (pEn && (pChData->nFlagCus3A & 0x2))
    {
        pEn->bAE = 1;
    }
    else
    {
        pEn->bAE = 0;
    }

    if (pEn && (pChData->nFlagCus3A & 0x8))
    {
        pEn->bAWB = 1;
    }
    else
    {
        pEn->bAWB = 0;
    }

    if (pEn && (pChData->nFlagCus3A & 0x10))
    {
        pEn->bAF = 1;
    }
    else
    {
        pEn->bAF = 0;
    }

    return 0;
}

inline int CameraIspEnableChannelInject3AMode(u32 nDevId, u32 nSerialCh, MS_BOOL bInject3AEn)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];

    if ((nDevId >= ISP_DEV_MAX) || (nSerialCh >= ISP_MAX_CHANNEL))
    {
        ISPMID_ERR("[%s] nDevId[%d] or ch[%d] out-of-range!\n", __FUNCTION__, nDevId, nSerialCh);
        return -1;
    }

    if (!pChData)
    {
        ISPMID_INFO(KERN_WARNING "Channel is invalid, nDevId[%d]Ch[%d], data:%p\n", nDevId, nSerialCh, pChData);
        return 0;
    }

    pChData->bInject3AEn = bInject3AEn;
    CameraIsp_3A_FrameCntInit(pChData, nSerialCh);

    return 0;
}

int CameraIspEnableInject3AMode(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn)
{
    if ((nDevId >= ISP_DEV_MAX) || (nSerialCh >= ISP_MAX_CHANNEL))
    {
        ISPMID_ERR("[%s] nDevId[%d] or ch[%d] out-of-range!\n", __FUNCTION__, nDevId, nSerialCh);
        return -1;
    }

    if (pEn && pEn->bInject3A)
    {
        g_tIspMidHandler[nDevId].bInject3AEn[nSerialCh] = 1;
    }
    else
    {
        g_tIspMidHandler[nDevId].bInject3AEn[nSerialCh] = 0;
    }

    CameraIspEnableChannelInject3AMode(nDevId, nSerialCh, g_tIspMidHandler[nDevId].bInject3AEn[nSerialCh]);

    ISPMID_DBG("[%d][%d] bInject3AEn = %d\n", nDevId, nSerialCh, g_tIspMidHandler[nDevId].bInject3AEn[nSerialCh]);

    return 0;
}

int CameraIsp_SensorI2cRead(u32 nDevId, unsigned int nCh, CusSensorI2cParam *ptI2cParam)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    SensorI2cParam_t tParam;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !IspMid_IsSensorBindExist(pChData->nSensorID))
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    memcpy(&tParam, ptI2cParam, sizeof(SensorI2cParam_t));
    DrvSensorI2cRead(pChData->nSensorID, &tParam);
    ptI2cParam->u32Data = tParam.u32Data;

    return 0;
}

int CameraIsp_SensorI2cWrite(u32 nDevId, unsigned int nCh, CusSensorI2cParam *ptI2cParam)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    SensorI2cParam_t tParam;

    if ((nCh >= ISP_MAX_CHANNEL) || !pChData || !IspMid_IsSensorBindExist(pChData->nSensorID))
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    memcpy(&tParam, ptI2cParam, sizeof(SensorI2cParam_t));
    DrvSensorI2cWrite(pChData->nSensorID, &tParam);

    return 0;
}

static IspFrameMetaData_t tIspFrameMetaDataPool[16];
static IspFramePtsData_t tIspFramePtsData[16];
static unsigned int nIspFramePtsDataIndex;

int CameraIsp_GetFrameMetaDataInfo(u32 nDevId, u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo)
{
    u16 u16PtsDataIndex = 0;
    int bRet = -1;

    if ((nSerialCh >= ISP_MAX_CHANNEL) || !ptFrameMetaInfo)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nSerialCh);
        return bRet;
    }

    for (u16PtsDataIndex = 0; u16PtsDataIndex < 16; u16PtsDataIndex++)
    {
        if (ptFrameMetaInfo->u64Pts == tIspFramePtsData[u16PtsDataIndex].u64FramePTS)
        {
            ptFrameMetaInfo->u32Shutter = tIspFrameMetaDataPool[tIspFramePtsData[u16PtsDataIndex].u32FenceID].u32Shutter;
            ptFrameMetaInfo->u32SensorGain = tIspFrameMetaDataPool[tIspFramePtsData[u16PtsDataIndex].u32FenceID].u32SensorGain;
            ptFrameMetaInfo->u32ColorTmp = tIspFrameMetaDataPool[tIspFramePtsData[u16PtsDataIndex].u32FenceID].u32ColorTmp;
            bRet = 0;
            break;
        }
    }

    return bRet;
}

inline int CameraIsp_SaveFrameMetaDataInfoToPool(IspMidChData_t *pChData)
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

int CameraIsp_SetNextFramePTS(u32 nDevId, u32 nSerialCh, CameraSetFramePts_t *ptSetFramePts)
{
    IspMidChData_t *pChData = NULL;
    u16 nFenceID;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
    if (!ptSetFramePts || !pChData)
    {
        ISPMID_ERR("[%s][%d][%d] pChData: %p, ptSetFramePts: %p\n", __FUNCTION__, nDevId, nSerialCh, pChData, ptSetFramePts);
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
        return -1;
    }

    nFenceID = pChData->nFrameCount % 16;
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
        {
            nIspFramePtsDataIndex = 0;
        }
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return 0;
}

int CameraIspEnableIrq(u32 nDevId, CameraIrqMode_e eMode, u32 u32Enable)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

    return DrvIspEnableIrq(nDevId, hIsp, (IspIrqMode_e)eMode, u32Enable);
}

int CameraIspCheckIrq(u32 nDevId, CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

    return DrvIspCheckIrq(nDevId, hIsp, (IspIrqMode_e)eMode, (IspIrqStatus_e *)eStatus);
}

int CameraIsp_GetIrqNum(u32 nDevId, u32 *pIrqNum)
{
    *pIrqNum = DrvIspGetIrqNum(nDevId);
    return 0;
}

int CameraCheckExtWdma420(void)
{
    return DrvIspIsExtWdma420();
}

int CameraCheckSegExtDma(void)
{
    return DrvIspIsSegExtDma();
}

int CameraIspAssignMetadataBuffer(u32 nDevId, u32 nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer)
{
    int nRet = 0;
    IspMidChData_t *pChData = NULL;
    MS_CAM_AF_WINDOW_TYPE_t stAfRoiMode = {0};
    unsigned int nCopySize = 0x1B00;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    if (nSerialCh >= ISP_MAX_CHANNEL)
    {
        ISPMID_ERR("%s, ch:%u out-of-range!\n", __FUNCTION__, nSerialCh);
        nRet = -1;
        goto CameraIspAssignMetadataBuffer_End;
    }

    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
    if (!pChData || !pstMetaBuffer)
    {
        ISPMID_ERR("[%s] pChData: %p, pstMetaBuffer: %p\n", __FUNCTION__, pChData, pstMetaBuffer);
        nRet = -1;
        goto CameraIspAssignMetadataBuffer_End;
    }

    pstMetaBuffer->MetadataType = 0;
    CameraGetAF_ROI_Mode(nDevId, nSerialCh, &stAfRoiMode);
    pstMetaBuffer->eWinLayout = (CameraAfRoiMode_e)stAfRoiMode.mode;
    pstMetaBuffer->u16WinBlockNumX = 16;
    pstMetaBuffer->u16WinBlockNumY = stAfRoiMode.u32_vertical_block_number;

    CameraGetAFWindow(nDevId, nSerialCh, &stAfRoiMode);
    memcpy(pstMetaBuffer->stWinPos, stAfRoiMode.stParaAPI, sizeof(pstMetaBuffer->stWinPos));

    if (pChData->tRefStatisticsBuf.pAF)
    {
        memcpy(pstMetaBuffer->MetaVal, pChData->tRefStatisticsBuf.pAF, nCopySize);
    }

CameraIspAssignMetadataBuffer_End:
    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return nRet;
}

int CameraIspConfigAckTie1(u32 nDevId, u32 nSerialCh, u8 bEn)
{
    int nRet = 0;
    IspMidChData_t *pChData = NULL;
    ISP_DRV_HANDLE hIsp = NULL;

    if ((nDevId >= ISP_DEV_MAX) || (nSerialCh >= ISP_MAX_CHANNEL))
    {
        ISPMID_ERR("[%s] nDevId[%d] or ch[%d] out-of-range!\n", __FUNCTION__, nDevId, nSerialCh);
        return -1;
    }

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    hIsp = DrvIspGetHandle(nDevId);
    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];

    if (!pChData || !hIsp)
    {
        ISPMID_ERR("[%s] pChData: %p, hIsp: %p\n", __FUNCTION__, pChData, hIsp);
        nRet = -1;
    }
    else
    {
        MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;

        if (!pCmdqIF)
        {
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
        }
        else if (g_tIspMidHandler[nDevId].nCmdQBufMode)
        {
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);
        }

        pChData->tIspAttr.bForceIspSclAckEnable = bEn ? 1 : 0;
        DrvIspConfigAckTie1(hIsp, 0, bEn ? 1 : 0);

        if (g_tIspMidHandler[nDevId].nCmdQBufMode)
        {
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return nRet;
}

inline void CameraIsp_TriggerFrameEvent(u32 nDev, u32 nSerialCh, u32 nType)
{
    IspmidFrameEvent(nDev, nSerialCh, nType);
}

void CameraIsp_TriggerAlgoEvent(u32 nDev, u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    IspmidAlgoEvent(nDev, nSerialCh, eType, bEn);
    ISPMID_DBG("ISP AlgoEvent, Ch=%d, Type=%d, En=%d\n", nSerialCh, eType, bEn);
}

void CameraIsp_ReopenEvent(u32 nDev, u32 nSerialCh)
{
    IspmidReopenEvent(nDev, nSerialCh);
    ISPMID_INFO(KERN_WARNING "ISP ReopenEvent, Ch=%d\n", nSerialCh);
}

int CameraISP_ImageGetResolution(u32 nDevId, u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth)
{
    IspMidChData_t *pChData = NULL;

    *pu32width = 0;
    *pu32height = 0;

    if (u32channel >= ISP_MAX_CHANNEL)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14472);
        return -1;
    }

    pChData = g_tIspMidHandler[nDevId].pChData[u32channel];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14479);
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

int CameraISP_ImageStoreGetCounter(u32 nDevId, u32 u32Channel, u32 *pu32IspImageStoreCounter)
{
    IspMidChData_t *pChData = NULL;

    if (u32Channel >= ISP_MAX_CHANNEL)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14512);
        return -1;
    }

    pChData = g_tIspMidHandler[nDevId].pChData[u32Channel];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14520);
        return -1;
    }

    *pu32IspImageStoreCounter = pChData->nIspImageStoreCounter & 0x7FFFFFFF;

    return 0;
}

void CameraISP_ImageStoreDoneProc(void *pData, void *pParam)
{
    IspMidChData_t *pChData = (IspMidChData_t *)pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14538);
        return;
    }

    if (pChData->nIspImageStoreCounter == 1)
    {
        ISP_DRV_HANDLE hIsp = DrvIspGetHandle(pChData->nDevId);
        DrvIspExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 1);
        ISPMID_DBG("\n[YUV ImageStoreDone]\n");
    }
    pChData->nIspImageStoreCounter++;
}

MS_BOOL CameraIspCheckExtDmaRequestFromTool(u32 nDevId, u32 nCh, ss_miu_addr_t *pAddr)
{
    MS_BOOL bRet = 0;
    IspMidChData_t *pChData = NULL;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14564);
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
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

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return bRet;
}

int CameraISP_ImageStoreEnable(u32 nDevId, u32 u32Channel, u32 u32Enable, ss_miu_addr_t u64PhysicalAddr, u32 u32Width, u32 u32Height, u32 u32Node)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[u32Channel];
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    CameraRawStoreCfg_t tRawStoreCfg;

    if ((u32Channel >= ISP_MAX_CHANNEL) || !pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14596);
        return -1;
    }

    if (u32Enable)
    {
        switch (u32Node)
        {
            case eRawStoreNode_P0HEAD:
            case eRawStoreNode_P1HEAD:
            case eRawStoreNode_P0TAIL:
            case eRawStoreNode_P1TAIL:
                if ((((pChData->tIspAttr.tCrop.w + 3) & ~3) != u32Width) || (pChData->tIspAttr.tCrop.h != u32Height))
                {
                    ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14619);
                    ISPMID_ERR("Input w,h=%d,%d, Ch w,h=%d,%d\n", u32Width, u32Height, pChData->tIspAttr.tCrop.w, pChData->tIspAttr.tCrop.h);
                    return -1;
                }
                if (u32Node == eRawStoreNode_P0TAIL)
                {
                    ISPMID_ERR("[%s] I6e don't support P0TAIL raw capture via DMA6! Please use P0HEAD node to capture\n", __FUNCTION__);
                    return -1;
                }
                break;
            case eRawStoreNode_ISPOUT:
            case eRawStoreNode_VDOS:
            case eRawStoreNode_ISPOUT_BEFORE_YEE:
            case eRawStoreNode_RGBIR_IR_ONLY:
            case eRawStoreNode_ISP1OUT:
                if ((u32Width != ((pChData->tIspAttr.u16IQWidth + 3) >> 2) * 4) || (pChData->tIspAttr.u16IQHeight != u32Height))
                {
                    ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14637);
                    ISPMID_ERR("Input w,h=%d,%d, Ch w,h=%d,%d\n", u32Width, u32Height, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);
                    return -1;
                }
                if (DrvIspIsExtWdma420() && ((u32Node == eRawStoreNode_ISPOUT) || (u32Node == eRawStoreNode_ISP1OUT)) && DrvIspIsExtWdmaActEnable(hIsp))
                {
                    ISPMID_ERR("[%s] DMA420 is NOT available!!!\n", __FUNCTION__);
                    return -1;
                }
                break;
            default:
                break;
        }

        if (DrvIspIsExtWdma420() && (u32Node == eRawStoreNode_ISPOUT))
        {
            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, CameraISP_ImageStoreLineCntHitProc, pChData);
        }

        if (DrvIspIsExtWdma420() && (u32Node == eRawStoreNode_ISPOUT) && (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME))
        {
            pChData->bReqExtDmaFrmToolEn = 1;
            pChData->u32ExtDmaCapBufMiuAddr = u64PhysicalAddr;
        }
        else
        {
            memset(&tRawStoreCfg, 0, sizeof(CameraRawStoreCfg_t));
            tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
            tRawStoreCfg.nWidth = u32Width;
            tRawStoreCfg.nHeight = u32Height;
            tRawStoreCfg.nPhysAddr[0] = u64PhysicalAddr;
            tRawStoreCfg.nPhysAddr[1] = u64PhysicalAddr;
            tRawStoreCfg.nPitch[0] = u32Width << 1;
            tRawStoreCfg.nPitch[1] = u32Width << 1;
            tRawStoreCfg.nIsRawStoreAutoMode = 1;
            tRawStoreCfg.u16DmaEn = u32Enable;
            tRawStoreCfg.u16CropEn = u32Enable;
            tRawStoreCfg.tExtWdmaCrop.width = u32Width;
            tRawStoreCfg.tExtWdmaCrop.height = u32Height;
            CameraRawStore(nDevId, u32Channel, u32Node, &tRawStoreCfg);
        }

        ISPMID_DBG("Node = %d, width:%d, height:%d, u64PhysicalAddr:0x%llx\n", u32Node, u32Width, u32Height, u64PhysicalAddr);
    }
    else
    {
        WDMA_PATH eExtWdmaPath;

        if (DrvIspIsExtWdma420() && (u32Node == eRawStoreNode_P0TAIL))
        {
            CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
            DrvIspRawStorePipeDisable(hIsp, 0);
            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
            if (g_tIspMidHandler[nDevId].nCmdQBufMode)
            {
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            }
            CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
        }
        else
        {
            switch (u32Node)
            {
                case eRawStoreNode_P0HEAD:
                    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);
                    CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
                    DrvIspRawStorePipeDisable(hIsp, 0);
                    DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
                    if (g_tIspMidHandler[nDevId].nCmdQBufMode)
                    {
                        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
                    }
                    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
                    break;
                case eRawStoreNode_P0TAIL:
                case eRawStoreNode_ISPOUT:
                case eRawStoreNode_ISPOUT_BEFORE_YEE:
                case eRawStoreNode_RGBIR_IR_ONLY:
                case eRawStoreNode_ISP1OUT:
                    if (u32Node == eRawStoreNode_ISPOUT)
                    {
                        eExtWdmaPath = ISP_WDMA_ISP_OUT;
                    }
                    else if (u32Node == eRawStoreNode_ISP1OUT)
                    {
                        eExtWdmaPath = ISP_WDMA_ISP_OUT;
                    }
                    else
                    {
                        eExtWdmaPath = ISP_WDMA_RGBIR_IN;
                    }
                    DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, NULL, NULL);
                    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
                    {
                        DrvIspExtWdmaActDisable(hIsp, eExtWdmaPath, 1);
                    }
                    ISPMID_DBG("Disable ISP ExtWDMA\n");
                    break;
                default:
                    break;
            }
        }
    }

    pChData->nIspImageStoreCounter = 0;

    return 0;
}

void CameraIsp_CaptureHdrRawRdmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = NULL;
    IspMidChData_t *pChData = (IspMidChData_t *)pData;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIFOld = NULL;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF = NULL;
    u32 nDevId = 0;

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14756);
        return;
    }

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    nDevId = pChData->nDevId;
    hIsp = DrvIspGetHandle(nDevId);

    if (pChData->nIspImageStoreCounter & 0x80000000)
    {
        if (((pChData->nIspImageStoreCounter & 0x7FFFFFFF) == 0) && pChData->nCapHdrPipeBufMiuAddr)
        {
            pCmdqIF = g_tIspMidHandler[nDevId].pLocalMhalCmdQ;
            if (pCmdqIF)
            {
                pCmdqIFOld = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
                g_tIspMidHandler[nDevId].pCurMhalCmdQ = pCmdqIF;
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);
                DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_RDMA1_DONE);
                CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_RDMA1_DONE);
                DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_RDMA1_DONE);
                DrvIspRawFetchPitchAddrConfig(hIsp, 1, g_tIspMidHandler[nDevId].tP1Buf.nWidth, g_tIspMidHandler[nDevId].tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, pChData->nCapHdrPipeBufMiuAddr, 0, g_tIspMidHandler[nDevId].tP1Buf.nHeight, g_tIspMidHandler[nDevId].tP1Buf.nPitch, 0);
                DrvIspSetDebugFenceID(hIsp, 5, 0xAA);
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
                g_tIspMidHandler[nDevId].pCurMhalCmdQ = pCmdqIFOld;
            }
            pChData->nIspImageStoreCounter++;
        }
        pChData->nIspImageStoreRdmaCounter++;
        ISPMID_DBG("[R1] VpeCmdQ = %p, (0x%x, 0x%x)\n", g_tIspMidHandler[nDevId].pCurMhalCmdQ, pChData->nIspImageStoreCounter, pChData->nIspImageStoreRdmaCounter);
    }
    else if (pChData->nIspImageStoreCounter)
    {
        if (DrvIspGetDebugFenceID(hIsp, 5) == 0xAA)
        {
            pCmdqIF = g_tIspMidHandler[nDevId].pLocalMhalCmdQ;
            if (pCmdqIF)
            {
                pCmdqIFOld = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
                g_tIspMidHandler[nDevId].pCurMhalCmdQ = pCmdqIF;
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);
                DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_RDMA1_DONE);
                CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_RDMA1_DONE);
                DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_RDMA1_DONE);
                DrvIspRawFetchPitchAddrConfig(hIsp, 1, g_tIspMidHandler[nDevId].tP1Buf.nWidth, g_tIspMidHandler[nDevId].tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr, 1, g_tIspMidHandler[nDevId].nP1HdrRingHeight, g_tIspMidHandler[nDevId].tP1Buf.nPitch, 0);
                DrvIspSetDebugFenceID(hIsp, 5, 0);
                CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
                g_tIspMidHandler[nDevId].pCurMhalCmdQ = pCmdqIFOld;
            }
            ISPMID_INFO(KERN_WARNING "\n[%s] Pipe1 RDMA ROLLBACK", __FUNCTION__);
        }
        else
        {
            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_RDMA1_DONE, NULL, NULL);
            pChData->nIspImageStoreCounter++;
            ISPMID_INFO(KERN_WARNING "\n[%s] Pipe1 RDMA DONE", __FUNCTION__);
        }
        pChData->nIspImageStoreRdmaCounter++;
        ISPMID_DBG("[R2] VpeCmdQ = %p, (0x%x, 0x%x)\n", g_tIspMidHandler[nDevId].pCurMhalCmdQ, pChData->nIspImageStoreCounter, pChData->nIspImageStoreRdmaCounter);
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
}

inline void CameraIsp_CaptureHdrRawWdmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = NULL;
    IspMidChData_t *pChData = (IspMidChData_t *)pData;
    u32 nDevId = 0;

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14853);
        return;
    }

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    nDevId = pChData->nDevId;
    hIsp = DrvIspGetHandle(nDevId);

    if (pChData->nIspImageStoreCounter++)
    {
        DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_WDMA1_DONE, NULL, NULL);
    }
    ISPMID_DBG("[%s] Done(%d)\n", __FUNCTION__, pChData->nIspImageStoreCounter);

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
}

int CameraIsp_CaptureHdrPipeRawImage(u32 nDevId, u32 u32nChannel, u32 u32Enable, ss_miu_addr_t u64PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[u32nChannel];

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode) || (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14940);
        return -1;
    }

    if ((pChData->tIspAttr.tCrop.w != u32Width) || (pChData->tIspAttr.tCrop.h != u32Height) || (pChData->tIspAttr.eIspDataPrecision != u32PixelDepth))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 14946);
        ISPMID_ERR("Input (w,h,d)=(%d,%d,%d), Ch (w,h,d)=(%d,%d,%d)\n", u32Width, u32Height, u32PixelDepth, pChData->tIspAttr.tCrop.w, pChData->tIspAttr.tCrop.h, pChData->tIspAttr.eIspDataPrecision);
        return -1;
    }

    if (u32Enable)
    {
        unsigned int nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);
        u32 nTempP1HdrRingHeight = 0;

        g_nIspSkipFuncFlag |= 0x2;

        DrvVifInputMaskFrameSync(nVifCh, 1, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifInputMaskFrameSync(nVifCh + 1, 1, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifTriggerMaskChange(nVifCh);
        CamOsMsSleep(66);
        ISPMID_DBG("~~~~~~ b: Vif(%d) Mask=[0x%x] En ~~~~~~\n", nVifCh, DrvIspVifGetInputMask(hIsp));

        DrvIspResetIp(hIsp, 0x8000);
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
        DrvIspSetIspInputMask(hIsp, 1, 1, 0, 0);
        DrvIspSetIspInputMask(hIsp, 0, 1, 0, 0);
        CameraIsp_WorkQueueFlush(pChData, 0, 0);
        DrvIspEnableHwRegShadow(hIsp, 0, 0);

        DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_WDMA1_DONE, CameraIsp_CaptureHdrRawWdmaDoneProc, pChData);
        pChData->nIspImageStoreCounter = 0;
        pChData->nIspImageStoreRdmaCounter = 0;
        pChData->nCapHdrPipeBufMiuAddr = u64PhysicalAddress;
        DrvIspRawStorePitchAddrConfig(hIsp, 1, 1, g_tIspMidHandler[nDevId].tP1Buf.nWidth, g_tIspMidHandler[nDevId].tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, pChData->nCapHdrPipeBufMiuAddr, 0, nTempP1HdrRingHeight);
        DrvIspRawFetchPipeDisable(hIsp, 1);
        DrvIspEnableHwRegShadow(hIsp, 0, 1);

        if (g_tIspMidHandler[nDevId].nCmdQBufMode)
        {
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }

        ISPMID_DBG("~~~~~~ a: Vif(%d) Mask=[0x%x] En ~~~~~~\n", nVifCh, DrvIspVifGetInputMask(hIsp));
        DrvVifInputMaskFrameSync(nVifCh, 0, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifInputMaskFrameSync(nVifCh + 1, 0, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifTriggerMaskChange(nVifCh);
    }
    else
    {
        unsigned int nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

        DrvVifInputMaskFrameSync(nVifCh, 1, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifInputMaskFrameSync(nVifCh + 1, 1, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifTriggerMaskChange(nVifCh);
        CamOsMsSleep(66);
        ISPMID_DBG("~~~~~~ b: Vif(%d) Mask=[0x%x] Dis ~~~~~~\n", nVifCh, DrvIspVifGetInputMask(hIsp));

        DrvIspResetIp(hIsp, 0x8000);
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
        DrvIspSetIspInputMask(hIsp, 1, 1, 0, 0);
        DrvIspSetIspInputMask(hIsp, 0, 1, 0, 0);
        CameraIsp_WorkQueueFlush(pChData, 0, 0);
        DrvIspEnableHwRegShadow(hIsp, 0, 0);

        DrvIspRawStorePitchAddrConfig(hIsp, 1, 1, g_tIspMidHandler[nDevId].tP1Buf.nWidth, g_tIspMidHandler[nDevId].tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr, 1, g_tIspMidHandler[nDevId].nP1HdrRingHeight);
        DrvIspRawFetchPitchAddrConfig(hIsp, 1, g_tIspMidHandler[nDevId].tP1Buf.nWidth, g_tIspMidHandler[nDevId].tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, g_tIspMidHandler[nDevId].tP1Buf.nMiuAddr, 1, g_tIspMidHandler[nDevId].nP1HdrRingHeight, g_tIspMidHandler[nDevId].tP1Buf.nPitch, 0);
        CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, CameraIsp_VifCh2IspPipe(pChData), 0);
        DrvIspEnableHwRegShadow(hIsp, 0, 1);

        if (g_tIspMidHandler[nDevId].nCmdQBufMode)
        {
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }

        ISPMID_DBG("~~~~~~ a: Vif(%d) Mask=[0x%x] Dis ~~~~~~\n", nVifCh, DrvIspVifGetInputMask(hIsp));
        DrvVifInputMaskFrameSync(nVifCh, 0, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifInputMaskFrameSync(nVifCh + 1, 0, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifTriggerMaskChange(nVifCh);

        g_nIspSkipFuncFlag &= ~0x2;
    }

    return 0;
}

inline void CameraIsp_CaptureRawDmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = NULL;
    IspMidChData_t *pChData = (IspMidChData_t *)pData;
    u32 nDevId = 0;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 15087);
        return;
    }

    nDevId = pChData->nDevId;
    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);
    hIsp = DrvIspGetHandle(nDevId);

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
    {
        u32 nCurWdmaDoneAfifoId = 0;
        u32 nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter(nDevId);
        u32 nCurWdmaDoneCh = 0;

        nCurWdmaDoneAfifoId = CameraIsp_GetNextAfifoId(hIsp, nCurChDataOpenedCounter, g_tIspMidHandler[nDevId].nCurAfifoId);
        nCurWdmaDoneCh = CameraIsp_GetIspChByAfifoId(nDevId, &nCurWdmaDoneAfifoId, nCurChDataOpenedCounter);
        if (g_tIspMidHandler[nDevId].pChData[nCurWdmaDoneCh]->nSensorID != pChData->nSensorID)
        {
            ISPMID_DBG("[S][Ch%d]\n", nCurWdmaDoneCh);
            goto CameraIsp_CaptureRawDmaDoneProc_End;
        }
    }

    if (pChData->nIspImageStoreCounter)
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
        if (pChData->nIspImageStoreCounter)
        {
            DrvIspRawStorePipeDisable(hIsp, 0);
            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
            ISPMID_DBG("[%s] Pipe0 DONE\n", __FUNCTION__);
        }
        if (g_tIspMidHandler[nDevId].nCmdQBufMode)
        {
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
    }

    ISPMID_DBG("[R]\n");
    pChData->nIspImageStoreCounter++;

CameraIsp_CaptureRawDmaDoneProc_End:
    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
}

int CameraIsp_CaptureRawImage(u32 nDevId, u32 u32nChannel, u32 u32Pipe, ss_miu_addr_t u64PhysicalAddress)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[u32nChannel];

    if (!pChData || !pChData->bChEnabled || (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 15148);
        return -1;
    }

    switch (u32Pipe)
    {
        case 0:
            CameraISP_ImageStoreEnable(nDevId, u32nChannel, 1, u64PhysicalAddress, ((pChData->tIspAttr.u16InWidth + 3) >> 2) << 2, pChData->tIspAttr.u16InHeight, eRawStoreNode_P0HEAD);
            DrvIsp_RegisterCallback(DrvIspGetHandle(nDevId), E_ISP_CB_TYPE_ISP_WDMA0_DONE, CameraIsp_CaptureRawDmaDoneProc, pChData);
            break;
        case 1:
            CameraIsp_CaptureHdrPipeRawImage(nDevId, u32nChannel, 1, u64PhysicalAddress, pChData->tIspAttr.u16InWidth, pChData->tIspAttr.u16InHeight, pChData->tIspAttr.eIspDataPrecision);
            break;
        default:
            break;
    }

    return 0;
}

inline void CameraCmdqRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask)
{
    MS_S32 nRet;

    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return;
    }

    nRet = g_tIspMidHandler[nDevId].pCurMhalCmdQ->MHAL_CMDQ_WriteRegCmdqMask(g_tIspMidHandler[nDevId].pCurMhalCmdQ, uRiuAddr, uVal, nMask);
    g_tIspMidHandler[nDevId].u32CmdQWriteBufIndex++;
    if (nRet)
    {
        ISPMID_ERR("CmdQ CameraCmdqRegWM error %d\n", nRet);
    }
}

inline void CameraCmdqRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal)
{
    MS_S32 nRet;

    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return;
    }

    nRet = g_tIspMidHandler[nDevId].pCurMhalCmdQ->MHAL_CMDQ_WriteRegCmdq(g_tIspMidHandler[nDevId].pCurMhalCmdQ, uRiuAddr, uVal);
    g_tIspMidHandler[nDevId].u32CmdQWriteBufIndex++;
    if (nRet)
    {
        ISPMID_ERR("CmdQ CameraCmdqRegW error %d\n", nRet);
    }
}

inline unsigned int CameraCmdqRegWMaskMulti(unsigned int nDevId, struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size)
{
    MS_U32 nRet;

    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return -1;
    }

    nRet = g_tIspMidHandler[nDevId].pCurMhalCmdQ->MHAL_CMDQ_WriteRegCmdqMaskMulti(g_tIspMidHandler[nDevId].pCurMhalCmdQ, (MHAL_CMDQ_MultiCmdBufMask_t *)pMultiCmdBufAddr, u16Size);
    g_tIspMidHandler[nDevId].u32CmdQWriteBufIndex += u16Size;
    if (nRet != u16Size)
    {
        ISPMID_ERR("CmdQ CameraCmdqRegWMaskMulti error %d\n", nRet);
    }

    return nRet;
}

inline int CameraCmdqPollWait(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int uMask, unsigned int u32TimeNs)
{
    MS_S32 nRet;

    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return -1;
    }

    nRet = g_tIspMidHandler[nDevId].pCurMhalCmdQ->MHAL_CMDQ_CmdqPollRegBits(g_tIspMidHandler[nDevId].pCurMhalCmdQ, uRiuAddr, uVal, uMask, 1);
    if (nRet)
    {
        ISPMID_ERR("CmdQ CameraCmdqRegW error %d\n", nRet);
    }

    return nRet;
}

inline void CameraCmdqCmdDelay(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uTimeNs)
{
    MS_S32 nRet;

    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return;
    }

    nRet = g_tIspMidHandler[nDevId].pCurMhalCmdQ->MHAL_CMDQ_CmdDelay(g_tIspMidHandler[nDevId].pCurMhalCmdQ, uTimeNs);
    if (nRet)
    {
        ISPMID_ERR("CameraCmdqCmdDelay error %d\n", nRet);
    }
}

inline void CameraCmdqBufModeRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBuf;
    u32 u32BufIndex;

    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return;
    }

    if (g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
    {
        if (g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] < (g_tIspMidHandler[nDevId].u32CmdQBufPoolMaxSize / sizeof(MHAL_CMDQ_MultiCmdBufMask_t)))
        {
            pCmdQBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr]);
            u32BufIndex = g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr];
            pCmdQBuf[u32BufIndex].u32RegAddr = uRiuAddr;
            pCmdQBuf[u32BufIndex].u16RegValue = uVal;
            pCmdQBuf[u32BufIndex].u16Mask = nMask;
            g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr]++;
            g_tIspMidHandler[nDevId].bCmdQBufdirty[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = 1;
        }
        else
        {
            ISPMID_ERR("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
        }
    }
}

inline void CameraCmdqBufModeRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBuf;
    u32 u32BufIndex;

    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return;
    }

    if (g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
    {
        if (g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] < (g_tIspMidHandler[nDevId].u32CmdQBufPoolMaxSize / sizeof(MHAL_CMDQ_MultiCmdBufMask_t)))
        {
            pCmdQBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr]);
            u32BufIndex = g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr];
            pCmdQBuf[u32BufIndex].u32RegAddr = uRiuAddr;
            pCmdQBuf[u32BufIndex].u16RegValue = uVal;
            pCmdQBuf[u32BufIndex].u16Mask = 0xFFFF;
            g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr]++;
            g_tIspMidHandler[nDevId].bCmdQBufdirty[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = 1;
        }
        else
        {
            ISPMID_ERR("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
        }
    }
}

inline unsigned int CameraCmdqBufModeRegWMaskMulti(unsigned int nDevId, struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBuf;
    u32 u32BufIndex;

    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return -1;
    }

    if (g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
    {
        if ((g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] + u16Size) < (g_tIspMidHandler[nDevId].u32CmdQBufPoolMaxSize / sizeof(MHAL_CMDQ_MultiCmdBufMask_t)))
        {
            pCmdQBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr]);
            u32BufIndex = g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr];
            memcpy(&pCmdQBuf[u32BufIndex], pMultiCmdBufAddr, u16Size * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));
            g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] += u16Size;
            g_tIspMidHandler[nDevId].bCmdQBufdirty[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = 1;
        }
        else
        {
            ISPMID_ERR("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
        }
    }

    return 0;
}

int CameraIspAddCmdqWaitEventCmd(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pCmdqIF, IspCmdqIrqEvent_e eIrqEvent)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    int nIspCmdqTrigBusId = DrvIspGetIspCmdqTrigBusId(nDevId, hIsp, eIrqEvent);

    if (nIspCmdqTrigBusId == -1)
    {
        nIspCmdqTrigBusId = E_MHAL_CMDQEVE_ISP_TRIG;
    }

    DrvIspForceCmdqIrq(hIsp, eIrqEvent, 0);
    DrvIspMaskCmdqIrq(hIsp, eIrqEvent, 0);
    pCmdqIF->MHAL_CMDQ_CmdqAddWaitEventCmd(pCmdqIF, nIspCmdqTrigBusId);
    DrvIspForceCmdqIrq(hIsp, eIrqEvent, 0);
    DrvIspMaskCmdqIrq(hIsp, eIrqEvent, 1);

    return 0;
}

void CameraIspChangeCmdqIfCallBack(u32 nDevId, IspCmdqIfCbMode_e eIspCmdqIfCbMode)
{
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

    if (eIspCmdqIfCbMode == E_ISP_CMDQIF_CB_NULL)
    {
        memset(&g_tIspMidHandler[nDevId].tIspCmdQ, 0, sizeof(IspCmdqIf_t));
        DrvIspChangeCmdqIF(hIsp, NULL);
    }
    else if (eIspCmdqIfCbMode == E_ISP_CMDQIF_CB_CMDQ_MODE)
    {
        g_tIspMidHandler[nDevId].tIspCmdQ.RegW = CameraCmdqRegW;
        g_tIspMidHandler[nDevId].tIspCmdQ.RegWM = CameraCmdqRegWM;
        g_tIspMidHandler[nDevId].tIspCmdQ.RegWMaskMulti = CameraCmdqRegWMaskMulti;
        g_tIspMidHandler[nDevId].tIspCmdQ.RegPollWait = CameraCmdqPollWait;
        g_tIspMidHandler[nDevId].tIspCmdQ.CmdDelay = CameraCmdqCmdDelay;
        DrvIspChangeCmdqIF(hIsp, &g_tIspMidHandler[nDevId].tIspCmdQ);
    }
    else
    {
        g_tIspMidHandler[nDevId].tIspCmdQ.RegW = CameraCmdqBufModeRegW;
        g_tIspMidHandler[nDevId].tIspCmdQ.RegWM = CameraCmdqBufModeRegWM;
        g_tIspMidHandler[nDevId].tIspCmdQ.RegWMaskMulti = CameraCmdqBufModeRegWMaskMulti;
        g_tIspMidHandler[nDevId].tIspCmdQ.RegPollWait = NULL;
        g_tIspMidHandler[nDevId].tIspCmdQ.CmdDelay = NULL;
        DrvIspChangeCmdqIF(hIsp, &g_tIspMidHandler[nDevId].tIspCmdQ);
    }
}

MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pNew, u8 bCmdQBufEn)
{
    MHAL_CMDQ_CmdqInterface_t *pOld = g_tIspMidHandler[nDevId].pCurMhalCmdQ;

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    g_tIspMidHandler[nDevId].pCurMhalCmdQ = pNew;
    g_tIspMidHandler[nDevId].nCmdQBufMode = bCmdQBufEn;

    if (bCmdQBufEn)
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
    }
    else if (pNew)
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);
    }
    else
    {
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
    }

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return pOld;
}

inline int CameraCmdqGetCmdqService(u32 nDevId)
{
    int sRet = 0;

    if (g_tIspMidHandler[nDevId].pLocalMhalCmdQ == NULL)
    {
        MHAL_CMDQ_BufDescript_t tCmdqBufDesp;

        memset(&tCmdqBufDesp, 0, sizeof(MHAL_CMDQ_BufDescript_t));
        tCmdqBufDesp.u32CmdqBufSizeAlign = 32;
        tCmdqBufDesp.u32CmdqBufSize = DrvIspGetCmdqBuffSizePerFrame() * 4;

        g_IspLoaclMhalCmdqAvailableID[nDevId] = MHAL_CMDQ_GetFreeId();
        if (g_IspLoaclMhalCmdqAvailableID[nDevId] < 0)
        {
            ISPMID_ERR("[%s] Can't Get ISP CmdQ Free ID!!\n", __FUNCTION__);
            CamOsPanic("BUG_ON!! Can't get CmdQ Service for ISP!!");
            return -1;
        }

        g_tIspMidHandler[nDevId].pLocalMhalCmdQ = MHAL_CMDQ_GetSysCmdqService(g_IspLoaclMhalCmdqAvailableID[nDevId], &tCmdqBufDesp, 0);
        if (g_tIspMidHandler[nDevId].pLocalMhalCmdQ == NULL)
        {
            ISPMID_ERR("[%s] Error, Can't get CmdQ Service!! CmdQ ID = %d\n", __FUNCTION__, g_IspLoaclMhalCmdqAvailableID[nDevId]);
            CamOsPanic("BUG_ON!! Can't get CmdQ Service for ISP!!");
            return -1;
        }

        ISPMID_DBG("[Dev %d]CmdQ Free ID = %d, IspLocalCmdQHnd = 0x%p\n", nDevId, g_IspLoaclMhalCmdqAvailableID[nDevId], g_tIspMidHandler[nDevId].pLocalMhalCmdQ);
    }

    return sRet;
}

void CameraCmdqReleaseCmdqService(u32 nDevId)
{
    if (g_tIspMidHandler[nDevId].pLocalMhalCmdQ)
    {
        MHAL_CMDQ_ReleaseSysCmdqService(g_IspLoaclMhalCmdqAvailableID[nDevId]);
        g_tIspMidHandler[nDevId].pLocalMhalCmdQ = NULL;
    }

    if (g_IspLoaclMhalCmdqAvailableID[nDevId] != -1)
    {
        MHAL_CMDQ_ReleaseId(g_IspLoaclMhalCmdqAvailableID[nDevId]);
        g_IspLoaclMhalCmdqAvailableID[nDevId] = -1;
    }
}

int CameraIspCmdqBuffer_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    ss_phys_addr_t nPhysAddr = 0;
    void *pVirtAddr;
    ss_miu_addr_t nMiuAddr = 0;
    u16 u16CmdQBuffNum = 2;
    u32 nReqSize;
    u8 u8CacheEn = 1;
    u32 u32CmdQBufferSize;
    u32 i;
    u32 nDevId;
    char stName0[10] = "ISP0_CMDQ";
    char stName1[10] = "ISP1_CMDQ";
    char *pName;

    if (!pOpenAttr || !pChData)
    {
        return -1;
    }

    nDevId = pChData->nDevId;
    if (nDevId >= ISP_DEV_MAX)
    {
        ISPMID_ERR("[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return -1;
    }

    if (g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nMiuAddr || g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
    {
        return -1;
    }

    pName = (nDevId == 0) ? stName0 : stName1;
    u32CmdQBufferSize = DrvIspGetCmdqBuffSizePerFrame();
    nReqSize = u32CmdQBufferSize * u16CmdQBuffNum;
    if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, pName, nReqSize, &nPhysAddr, &pVirtAddr, &nMiuAddr, u8CacheEn) == 0)
    {
        memset(pVirtAddr, 0, nReqSize);
        g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.pVirt = pVirtAddr;
        g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nMiuAddr = nMiuAddr;
        g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nPhysAddr = nPhysAddr;
        g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nBufSize = nReqSize;
        g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nWidth = 0;
        g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nHeight = 0;
        g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nPitch = 0;

        g_tIspMidHandler[nDevId].hCmdQBufPoolHandler = BufPoolInit(u16CmdQBuffNum, u32CmdQBufferSize, nPhysAddr, pVirtAddr, nMiuAddr);
        if (g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
        {
            g_tIspMidHandler[nDevId].u32CmdQBufPoolMaxSize = u32CmdQBufferSize;
            g_tIspMidHandler[nDevId].u32CmdQBufWritePtr = 1;
            for (i = 0; i < u16CmdQBuffNum; i++)
            {
                g_tIspMidHandler[nDevId].hRefCmdQBufHandler[i] = BufPoolGet(g_tIspMidHandler[nDevId].hCmdQBufPoolHandler);
                g_tIspMidHandler[nDevId].bCmdQBufdirty[i] = 0;
                g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[i] = 0;
                ISPMID_INFO(KERN_WARNING "[%s]WrPtr:%d, Ref:0x%px, BufVir:0x%px\n", __FUNCTION__, i, g_tIspMidHandler[nDevId].hRefCmdQBufHandler[i], BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[i]));
            }
        }
        else
        {
            g_tIspMidHandler[nDevId].hCmdQBufPoolHandler = NULL;
            CamOsPanic("CameraIspCmdqBuffer_Init Fail by BufPoolInit is NULL; BUG_ON(1)");
            return -1;
        }
    }
    else
    {
        memset(&g_tIspMidHandler[nDevId].tCmdQBufPoolInfo, 0, sizeof(g_tIspMidHandler[nDevId].tCmdQBufPoolInfo));
        CamOsPanic("CameraIspCmdqBuffer_Init Fail by Memory allocate is FAIL; BUG_ON(1)");
        return -1;
    }

    if (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_FRAME)
    {
        ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

        DrvIspForceCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE, 0);
        DrvIspForceCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE, 0);
        DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
        DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE);
        DrvIspMaskCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE, 0);

        g_tIspMidHandler[nDevId].pCurMhalCmdQ = NULL;
        g_tIspMidHandler[nDevId].nCmdQBufMode = 1;
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);

        gu16CmdIspIdleFenceId[nDevId] = 0;
        g_tIspMidHandler[nDevId].nWdmaFenceID = (DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0) == 0x22B0) ? 0 : DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0);
    }

    return 0;
}

int CameraIspCmdqBuffer_DeInit(IspMidChData_t *pChData, u32 u32OpenCnt)
{
    u32 nDevId;

    if (!pChData)
    {
        return -1;
    }

    if (u32OpenCnt == 0)
    {
        nDevId = pChData->nDevId;

        if (g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
        {
            BufPoolRelease(g_tIspMidHandler[nDevId].hCmdQBufPoolHandler);
            g_tIspMidHandler[nDevId].hCmdQBufPoolHandler = NULL;
        }

        if (g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nMiuAddr)
        {
            CameraFreeDmaBuffer(pChData->nDevId, g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nMiuAddr, g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.pVirt, g_tIspMidHandler[nDevId].tCmdQBufPoolInfo.nBufSize);
            memset(&g_tIspMidHandler[nDevId].tCmdQBufPoolInfo, 0, sizeof(g_tIspMidHandler[nDevId].tCmdQBufPoolInfo));
        }

        if (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_FRAME)
        {
            ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

            DrvIspForceCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE, 0);
            DrvIspForceCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE, 0);
            DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
            DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE);
            DrvIspMaskCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE, 1);

            g_tIspMidHandler[nDevId].pCurMhalCmdQ = NULL;
            g_tIspMidHandler[nDevId].nCmdQBufMode = 0;
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
        }
    }

    return 0;
}

int CameraIspCmdqBuffer_GetNextWrBufPtr(IspMidChData_t *pChData)
{
    BufHandle pNextWrBufPtr;
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBufOld = NULL, *pCmdQBufNew;
    u32 u32NumOfWrBuf = 0;
    u32 nDevId;

    if (!pChData)
    {
        return -1;
    }

    nDevId = pChData->nDevId;
    if (!g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
    {
        return -1;
    }

    if ((g_tIspMidHandler[nDevId].bCmdQBufdirty[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] == 1) && g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr])
    {
        pCmdQBufOld = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr]);
        u32NumOfWrBuf = g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr];
    }

    g_tIspMidHandler[nDevId].u32CmdQBufWritePtr = (g_tIspMidHandler[nDevId].u32CmdQBufWritePtr + 1) % 2;

    pNextWrBufPtr = BufPoolGet(g_tIspMidHandler[nDevId].hCmdQBufPoolHandler);
    if (pNextWrBufPtr)
    {
        g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = pNextWrBufPtr;
    }
    else
    {
        BufPoolPut(g_tIspMidHandler[nDevId].hCmdQBufPoolHandler, g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr]);
        g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = BufPoolGet(g_tIspMidHandler[nDevId].hCmdQBufPoolHandler);
        if (!g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr])
        {
            return -1;
        }
    }

    g_tIspMidHandler[nDevId].bCmdQBufdirty[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = 0;
    g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = 0;

    pCmdQBufNew = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr]);
    if (u32NumOfWrBuf && pCmdQBufOld && pCmdQBufNew)
    {
        memcpy(pCmdQBufNew, pCmdQBufOld, u32NumOfWrBuf * sizeof(MHAL_CMDQ_MultiCmdBufMask_t));
        g_tIspMidHandler[nDevId].bCmdQBufdirty[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = 1;
        g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] += u32NumOfWrBuf;
    }

    return 0;
}

int CameraIspCmdqBuffer_FinishBufferWrite(IspMidChData_t *pChData)
{
    u32 nDevId;

    if (!pChData)
    {
        return -1;
    }

    nDevId = pChData->nDevId;
    if (!g_tIspMidHandler[nDevId].hCmdQBufPoolHandler)
    {
        return -1;
    }

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
    {
        if (g_tIspMidHandler[nDevId].pLocalMhalCmdQ)
        {
            ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
            MHAL_CMDQ_CmdqInterface_t *pCmdqIFOld = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
            MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler[nDevId].pLocalMhalCmdQ;
            s32 s32LastBufIndex = g_tIspMidHandler[nDevId].u32CmdQBufWritePtr;
            u16 u16CurFence;

            g_tIspMidHandler[nDevId].pCurMhalCmdQ = pCmdqIF;
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);

            DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
            CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE);
            DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
            DrvIspMaskCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE, 0);

            pCmdqIF->MHAL_CMDQ_WriteRegCmdqMaskMulti(pCmdqIF, (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[s32LastBufIndex]), g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32LastBufIndex]);
            DrvIspSetDebugFenceID(hIsp, 2, ++gu16CmdIspIdleFenceId[nDevId]);
            pCmdqIF->MHAL_CMDQ_KickOffCmdq(pCmdqIF);

            u16CurFence = DrvIspGetDebugFenceID(hIsp, 2);
            (void)u16CurFence;

            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            g_tIspMidHandler[nDevId].pCurMhalCmdQ = pCmdqIFOld;
            g_tIspMidHandler[nDevId].bCmdQBufdirty[s32LastBufIndex] = 0;
            g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize = (g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32LastBufIndex] > g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize) ? g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32LastBufIndex] : g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize;
            g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32LastBufIndex] = 0;
        }
        else
        {
            g_tIspMidHandler[nDevId].bCmdQBufdirty[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] = 1;
            g_tIspMidHandler[nDevId].bCmdQBufdirty[(g_tIspMidHandler[nDevId].u32CmdQBufWritePtr + 1) % 2] = 0;
            g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize = (g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] > g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize) ? g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[g_tIspMidHandler[nDevId].u32CmdQBufWritePtr] : g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize;
        }
    }
    else if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
    {
        if (g_tIspMidHandler[nDevId].pLocalMhalCmdQ)
        {
            ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
            MHAL_CMDQ_CmdqInterface_t *pCmdqIFOld = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
            MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler[nDevId].pLocalMhalCmdQ;
            s32 s32LastBufIndex = g_tIspMidHandler[nDevId].u32CmdQBufWritePtr;

            g_tIspMidHandler[nDevId].pCurMhalCmdQ = pCmdqIF;
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_MODE);

            pCmdqIF->MHAL_CMDQ_WriteRegCmdqMaskMulti(pCmdqIF, (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[s32LastBufIndex]), g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32LastBufIndex]);
            g_tIspMidHandler[nDevId].bCmdQBufdirty[s32LastBufIndex] = 0;
            g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize = (g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32LastBufIndex] > g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize) ? g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32LastBufIndex] : g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize;
            g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32LastBufIndex] = 0;

            DrvIspSetDebugFenceID(hIsp, 2, ++gu16CmdIspIdleFenceId[nDevId]);

            DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
            CameraIspAddCmdqWaitEventCmd(nDevId, pCmdqIF, E_ISP_CMDQ_IRQ_IDLE);
            DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
            DrvIspMaskCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE, 0);

            DrvIspSetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0, g_tIspMidHandler[nDevId].nRdmaFenceID[0]);
            DrvIspSetIspInputMaskRegShadow(hIsp, 0, 0);
            CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, CameraIsp_VifCh2IspPipe(pChData), 1);
            {
                u32 nCurChOpenCnt = CameraIsp_ChDataOpenedCounter(nDevId);
                u32 u32NextAfifoSel = CameraIsp_GetNextAfifoId(hIsp, nCurChOpenCnt, g_tIspMidHandler[nDevId].nCurAfifoId);

                DrvIspVifVcMux2PipeSelect(hIsp, 0, 1, u32NextAfifoSel);
            }
            pCmdqIF->MHAL_CMDQ_KickOffCmdq(pCmdqIF);

            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            g_tIspMidHandler[nDevId].pCurMhalCmdQ = pCmdqIFOld;
        }
    }
    else
    {
        MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler[nDevId].pCurMhalCmdQ;
        s32 s32BufIndex = g_tIspMidHandler[nDevId].u32CmdQBufWritePtr;

        if (g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32BufIndex])
        {
            pCmdqIF->MHAL_CMDQ_WriteRegCmdqMaskMulti(pCmdqIF, (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[s32BufIndex]), g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32BufIndex]);
        }

        g_tIspMidHandler[nDevId].bCmdQBufdirty[s32BufIndex] = 0;
        g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize = (g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32BufIndex] > g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize) ? g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32BufIndex] : g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize;
        g_tIspMidHandler[nDevId].u32RefCmdQWriteBufIndex[s32BufIndex] = 0;
    }

    return 0;
}

inline int CameraIspCmdqBuffer_Process(IspMidChData_t *pChData)
{
    return 0;
}

int CameraIspCmdqBuffer_CleanCmdq(IspMidChData_t *pChData, u32 u32OpenCnt)
{
    ISP_DRV_HANDLE hIsp;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;
    u32 nDevId;

    if (!pChData)
    {
        return -1;
    }

    nDevId = pChData->nDevId;
    if (!g_tIspMidHandler[nDevId].hCmdQBufPoolHandler || u32OpenCnt)
    {
        return -1;
    }

    hIsp = DrvIspGetHandle(nDevId);
    pCmdqIF = g_tIspMidHandler[nDevId].pLocalMhalCmdQ;
    if (pCmdqIF)
    {
        if (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_FRAME)
        {
            DrvIspResetIp(hIsp, 1);
        }
        pCmdqIF->MHAL_CMDQ_ClearTriggerEvent(pCmdqIF);
        pCmdqIF->MHAL_CMDQ_CmdqAbortBuffer(pCmdqIF);
        if (pCmdqIF->MHAL_CMDQ_CmdqResetEngine(pCmdqIF))
        {
            ISPMID_ERR("[%s] Reset Cmdq Fail\n", __FUNCTION__);
        }
        pCmdqIF->MHAL_CMDQ_ClearTriggerEvent(pCmdqIF);
    }

    return 0;
}

void CameraOS_MutexLock(u32 nDevId)
{
    if (g_Ispmid_globallock_Inited[nDevId])
    {
        CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);
    }
}

void CameraOS_MutexUnlock(u32 nDevId)
{
    if (g_Ispmid_globallock_Inited[nDevId])
    {
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
    }
}

void IspMidEarlyInit(void)
{
    u32 nCh, nDevId;

    memset(g_u32Wdma2IspDevIdMap, 0, sizeof(g_u32Wdma2IspDevIdMap) / sizeof(u32));
    memset(&g_stIspMidSysInfo, 0, sizeof(g_stIspMidSysInfo));
    CamOsMutexInit(&g_stIspMidSysInfo.stIspMidSysLock);

    for (nDevId = 0; nDevId < ISP_DEV_MAX; nDevId++)
    {
        memset(&g_tIspMidHandler[nDevId], 0, sizeof(IspMidHandle_t));
        CamOsMutexInit(&g_tIspMidHandler[nDevId].tGlobalLock);
        g_Ispmid_globallock_Inited[nDevId] = 1;

        g_tIspMidHandler[nDevId].tMemAlloc.alloc = CameraMemAlloc;
        g_tIspMidHandler[nDevId].tMemAlloc.free = CameraMemFree;
        g_tIspMidHandler[nDevId].tMemAlloc.map = CameraMemMap;
        g_tIspMidHandler[nDevId].tMemAlloc.unmap = CameraMemUnmap;
        g_tIspMidHandler[nDevId].tMemAlloc.flush_cache = CameraFlushCache;

        for (nCh = 0; nCh < ISP_MAX_CHANNEL; nCh++)
        {
            g_tIspMidHandler[nDevId].nCtrlFlag[nCh] = 0x7F;
        }

        {
            ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

            g_tIspMidHandler[nDevId].hProcFrameQueue[0] = IspFrameCtxtRingBufCreate(0x70, 0x40);
            g_tIspMidHandler[nDevId].hProcFrameQueue[1] = IspFrameCtxtRingBufCreate(0x70, 0x40);
            IspMidThreadWqInit(nDevId, &g_tIspMidHandler[nDevId].tSensorWorkQ);

            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_OUT_DMA_DONE, NULL, NULL);
            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_RDMA1_DONE, NULL, NULL);
            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, NULL, NULL);
            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
            DrvIsp_RegisterCallback(hIsp, E_ISP_CB_TYPE_ISP_WDMA1_DONE, NULL, NULL);

            DrvIspPowerOff(nDevId, hIsp, 0);
        }
    }

    _IspMid_ReadChipInfo();
}

void CameraFinalRelease(void)
{
    u32 nDevId;

    for (nDevId = 0; nDevId < ISP_DEV_MAX; nDevId++)
    {
        IspFrameCtxtRingBufRelease(g_tIspMidHandler[nDevId].hProcFrameQueue[0]);
        IspFrameCtxtRingBufRelease(g_tIspMidHandler[nDevId].hProcFrameQueue[1]);
        IspMidThreadWqDeinit(nDevId, &g_tIspMidHandler[nDevId].tSensorWorkQ);
        CamOsMutexDestroy(&g_tIspMidHandler[nDevId].tGlobalLock);
        g_Ispmid_globallock_Inited[nDevId] = 0;
    }

    CamOsMutexDestroy(&g_stIspMidSysInfo.stIspMidSysLock);
    memset(g_u32Wdma2IspDevIdMap, 0, sizeof(g_u32Wdma2IspDevIdMap) / sizeof(u32));
    memset(&g_stIspMidSysInfo, 0, sizeof(g_stIspMidSysInfo));
}

int CameraDebugShowInfo(u32 nDevId, char *sBuf, u32 nMaxLen)
{
    char *sStr = sBuf;
    int iFilled = 0;
    IspMidChDbgInfo_t *pInfo;
    u32 nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter(nDevId);
    u32 nCh;
    u32 nLineOffset = 0, nPreFilled;

    if ((nCurChDataOpenedCounter == 0) || (nCurChDataOpenedCounter > ISP_MAX_CHANNEL) || (nDevId >= ISP_DEV_MAX))
    {
        return 0;
    }

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "Build Info\t: [%s] [%s]\n", "Jun 18 2024", "15:24:47");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "ChipRev: %d, Bus: %d, ResId: %d\n", g_ChipInfo.u32ChipRevision, g_ChipInfo.tDramInfo.nBusWidth, g_ChipInfo.u16ResolutionId);
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "Dev ID = %d, Total ISP process channel num : %d\n", nDevId, nCurChDataOpenedCounter);
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " ==========================================================================================================================================\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "  Ch  InW  InH Mod HDR 3DNR Rot Fmt BayID RGBIR SnrID WdmaID ShDly GnDly ShDiff GnDiff CtrlFlag Cus3A GrpID SyncTyp  nFrmCnt MaxUse RdmaY2b\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " ------------------------------------------------------------------------------------------------------------------------------------------\n");

    for (nCh = 0; nCh < ISP_MAX_CHANNEL; nCh++)
    {
        IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];

        if (pChData && pChData->bChEnabled)
        {
            nPreFilled = iFilled;
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled,
                                     "  %2d %4d %4d   %d   %d    %d   %d  %2d     %d     %d 0x%03x 0x%04x     %d     %d      %d      %d     0x%02x  0x%02x     %d  0x%04x %8lld      %d       %d\n",
                                     nCh, pChData->tIspAttr.tCrop.w, pChData->tIspAttr.tCrop.h, pChData->tIspAttr.eMode, pChData->tIspAttr.eHdrType, pChData->n3DnrLevel, pChData->tIspAttr.eIspRotType,
                                     pChData->tIspAttr.eIspDataPrecision, pChData->tIspAttr.eSnrBayerID, pChData->tIspAttr.eSnrRgbIrId, pChData->nSensorID & 0xFFF, (u16)pChData->nIspChWdmaID,
                                     pChData->tSrInfo.nAEShutterDelay, pChData->tSrInfo.nAEGainDelay, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff,
                                     pChData->nCtrlFlag, pChData->nFlagCus3A, 0, 0, pChData->nFrameCount, BufPoolGetMaxUsed(pChData->hHwStatisticsBufPoolHandler), pChData->tIspAttr.bRdmaY2bEnable);
            nLineOffset = iFilled - nPreFilled;
            if (iFilled >= (nMaxLen - nLineOffset))
            {
                break;
            }
        }
    }

    if (iFilled >= (nMaxLen - nLineOffset))
    {
        goto BUFFER_FULL;
    }
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " ==========================================================================================================================================\n");

    if (iFilled >= (nMaxLen - nLineOffset - (nLineOffset * 3)))
    {
        goto BUFFER_FULL;
    }
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "\n ===========================================================================================================================================\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "  Ch fps   VifCnt(done)  MetaFID(done)   CtxCnt  IQFsCnt(Lost) DGainCnt(Lost)  FDIrqCnt Time(SW) Time(HW)  FenceID MLost  StatsPut  StatsGet\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " -------------------------------------------------------------------------------------------------------------------------------------------\n");

    for (nCh = 0; nCh < ISP_MAX_CHANNEL; nCh++)
    {
        IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];

        if (pChData && pChData->bChEnabled && (IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_REALTIME_SINGLE))
        {
            pInfo = &pChData->tDbgInfo;
            nPreFilled = iFilled;
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled,
                                     "  %2d  %2d %8lld(%4d) %8lld(%4d) %8d %8d(%4d) %8d(%4d)  %8d     %4d    %5d %8d  %4d  %8d  %8d\n",
                                     nCh, pChData->fps, pChData->u64CurVifFrameCnt, (u32)pChData->nLast3ASensorFID % 10000, pChData->u64CtxProcFrameID, (u32)pChData->u64FDProcFrameID % 10000,
                                     pChData->u32CurFrameCnt, pChData->u32ApplyIQFsCnt, pChData->u32ApplyIQFsLostCnt, pChData->u32ApplyDGainCnt, pChData->u32ApplyDGainLostCnt,
                                     DrvIspGetFrameDoneIrqsCnt(pChData->nDevId, nCh), pChData->u32SwProcTime, pChData->u32HwProcTime * 100, pChData->u32RdmaFenceId, pChData->u32MloadLostCnt,
                                     pInfo->nStatistBufGetCnt, pInfo->nStatistBufPutCnt);
            nLineOffset = iFilled - nPreFilled;
            if (iFilled >= (nMaxLen - nLineOffset))
            {
                break;
            }
        }
    }

    if (iFilled >= (nMaxLen - nLineOffset))
    {
        goto BUFFER_FULL;
    }
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " ===========================================================================================================================================\n");

    if (iFilled >= (nMaxLen - (nLineOffset * 3)))
    {
        goto BUFFER_FULL;
    }

    if (iFilled >= (nMaxLen - nLineOffset))
    {
        goto BUFFER_FULL;
    }
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "HdrRing\t: %d\n", gnHdrRingDivider[nDevId]);
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "MaxCmdQWr\t: %d\n", g_tIspMidHandler[nDevId].u32CmdQBufMaxWrSize);

    {
        ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);

        if (g_tIspMidHandler[nDevId].pChData[0] && (IspMid_GetCtrlMode(g_tIspMidHandler[nDevId].pChData[0]->eRunningMode) == E_CTRL_REALTIME_SINGLE))
        {
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "IQ Fence(Done)\t: %u(%u)\n", gu16CmdIspIdleFenceId[nDevId], DrvIspGetDebugFenceID(hIsp, 2));
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "WDMA420 Fence(Done): %u(%u)\n", (u16)g_tIspMidHandler[nDevId].nWdmaFenceID, DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0));

            if (g_nIspSkipFuncFlag & 0x8)
            {
                unsigned int i, j;
                MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBuf;

                for (i = 0; i < 2; i++)
                {
                    pCmdQBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler[nDevId].hRefCmdQBufHandler[i]);
                    for (j = 0; j < 50; j++)
                    {
                        iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "CmdQBuf\t: %u 0x%x, %d\n", j, pCmdQBuf[j].u32RegAddr, pCmdQBuf[j].u16RegValue);
                    }
                }
            }
        }
        else
        {
            if (g_tIspMidHandler[nDevId].pChData[0] && (IspMid_GetCtrlMode(g_tIspMidHandler[nDevId].pChData[0]->eRunningMode) == E_CTRL_REALTIME_MULTI))
            {
                iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "IQ Fence(Done)\t: %u(%u)\n", gu16CmdIspIdleFenceId[nDevId], DrvIspGetDebugFenceID(hIsp, 2));
            }

            if (iFilled >= (nMaxLen - (nLineOffset * 3)))
            {
                goto BUFFER_FULL;
            }
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "[0]RDMA debug Info\t: 0x%04x\n", DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE1));
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "[0]RDMA Fence(ctx/riu/pop): (%u/%u/%u)\n", (u16)g_tIspMidHandler[nDevId].nRdmaFenceID[0], DrvIspGetRdmaFenceID(hIsp, E_ISP_DMA_PIPE0), (u16)g_tIspMidHandler[nDevId].nFDLastRdmaFenceID[0]);
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "[0]FD_FrameCounter: %u\n", g_tIspMidHandler[nDevId].nFrameDoneProcFrameModeCounter[0]);

            if (iFilled >= (nMaxLen - nLineOffset))
            {
                goto BUFFER_FULL;
            }
            {
                IspMidThreadWqPool_t *pstWq = &g_tIspMidHandler[nDevId].tSensorWorkQ;

                iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "IspMidThreadWq Info\t: ErrCnt: %u, ProcCnt: %u, (%u, %u, %u, %u)\n", g_tIspMidHandler[nDevId].nAddWqErrCnt, g_tIspMidHandler[nDevId].uSensorFrameDoneProcCnt, IspMidThreadWqStatusNumWorks(pstWq), IspMidThreadWqStatusWorkCounter(pstWq), IspMidThreadWqStatusFuncCounter(pstWq), IspMidThreadWqStatusTimeoutCounter(pstWq));
            }
        }
    }

    if (iFilled >= (nMaxLen - nLineOffset))
    {
        goto BUFFER_FULL;
    }
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "IspDriverThreadWq Info\t: (%u, %u, %u, %u)\n", IspDriverThreadWqStatusNumWorks(nDevId), IspDriverThreadWqStatusWorkCounter(nDevId), IspDriverThreadWqStatusFuncCounter(nDevId), IspDriverThreadWqStatusTimeoutCounter(nDevId));

    if (g_tIspMidHandler[nDevId].pChData[0])
    {
        pInfo = &g_tIspMidHandler[nDevId].pChData[0]->tDbgInfo;
        iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "AWB\t\t: R=%u, GR=%u, GB=%u, B=%u \n", pInfo->nAwbR, pInfo->nAwbGR, pInfo->nAwbGB, pInfo->nAwbB);
    }
    goto BUFFER_END;

BUFFER_FULL:
    ISPMID_ERR("Warning!!! [%s] buffer full, over PAGE_SIZE(0x%x), skip some info, Filled = 0x%x, LineOffset = 0x%x\n", __FUNCTION__, nMaxLen, iFilled, nLineOffset);

BUFFER_END:
    sStr[iFilled] = 0;

    return iFilled;
}

inline void CameraDebugSetSensorFPS(u32 nSnrId, u32 nVifCh, unsigned int nFps)
{
    if (!(g_nIspSkipFuncFlag & 0x1))
    {
        DrvSensorSetFPS(nSnrId, nFps);
        DrvSensorAeNotify(nVifCh, E_SENSOR_FRAME_ACTIVE);
    }
}

MLOAD_HANDLE CameraDebugGetMloadHandle(void)
{
    return g_tIspMidHandler[0].pChData[0]->hMload;
}

void CameraDebugSetControlFlag(u32 nDevId, int nCh, u32 nItem, unsigned char bEn)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];

    if (!pChData)
    {
        if (bEn)
        {
            g_tIspMidHandler[nDevId].nCtrlFlag[nCh] |= (1 << nItem);
        }
        else
        {
            g_tIspMidHandler[nDevId].nCtrlFlag[nCh] &= ~(1 << nItem);
        }
        g_tIspMidHandler[nDevId].nCtrlFlag[nCh] |= 0x80000000;
        ISPMID_DBG("[%d][%d] pChData:[%p], nCtrlFlag = 0x%x\n", nDevId, nCh, pChData, g_tIspMidHandler[nDevId].nCtrlFlag[nCh]);
    }
    else
    {
        if (bEn)
        {
            pChData->nCtrlFlag |= (1 << nItem);
        }
        else
        {
            pChData->nCtrlFlag &= ~(1 << nItem);
        }
        ISPMID_DBG("[%d][%d] pChData:[%p], nCtrlFlag = 0x%x\n", nDevId, nCh, pChData, pChData->nCtrlFlag);
    }
}

void CameraDebugAE(u32 nDevId, int nCh, int cmd, int val)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    MS_S32 *pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pChData);
        return;
    }

    pData = (MS_S32 *)&pChData->tAe.tAeDbg;
    if ((cmd * sizeof(MS_S32)) < sizeof(AEDEBUG_t))
    {
        pData[cmd] = val;
    }
    else
    {
        ISPMID_DBG("[DbgAE] cmd out of range!!\n");
    }
}

void CameraDebugAWB(u32 nDevId, int nCh, int cmd, int val)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    MS_S32 *pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pChData);
        return;
    }

    pData = (MS_S32 *)&pChData->tAwb.tAwbDbg;
    if ((cmd * sizeof(MS_S32)) < sizeof(AWBDEBUG_t))
    {
        pData[cmd] = val;
    }
    else
    {
        ISPMID_DBG("[DbgAWB] cmd out of range!!\n");
    }
}

void CameraDebugAF(int nCh, int cmd, int val)
{
}

void CameraDebugIQ(u32 nDevId, int nCh, int cmd, int val)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];
    MS_S32 *pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch:%d data:%p\n", __FUNCTION__, nCh, pChData);
        return;
    }

    pData = (MS_S32 *)&pChData->tIq[pChData->ntIq_active_index].tIqDbg;
    if ((cmd * sizeof(MS_S32)) < sizeof(IQDEBUG_t))
    {
        pData[cmd] = val;
    }
    else
    {
        ISPMID_DBG("[DbgIQ] cmd out of range!!\n");
    }
}

void CameraSetChDebugLevel(u32 nDevId, u32 nCh, u32 nLevel, u32 nEn)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];

    if (nLevel > E_CAMERA_DBG_LV_31)
    {
        ISPMID_ERR("[%s] Dev: %d, Ch: %d, data:%p, Level = %d\n", __FUNCTION__, nDevId, nCh, pChData, nLevel);
        return;
    }

    if (!pChData)
    {
        if (nEn)
        {
            g_tIspMidHandler[nDevId].nDebugLevel[nCh] |= (1 << nLevel);
        }
        else
        {
            g_tIspMidHandler[nDevId].nDebugLevel[nCh] &= ~(1 << nLevel);
        }
        ISPMID_DBG("[%d][%d] nDebugLevel = 0x%x\n", nDevId, nCh, g_tIspMidHandler[nDevId].nDebugLevel[nCh]);
    }
    else
    {
        if (nEn)
        {
            pChData->nDebugLevel |= (1 << nLevel);
        }
        else
        {
            pChData->nDebugLevel &= ~(1 << nLevel);
        }
        ISPMID_DBG("[%d][%d] nDebugLevel = 0x%x\n", nDevId, nCh, pChData->nDebugLevel);
    }
}

int CameraCheckChDbgLv(u32 nDevId, u32 nCh, CameraDbgLv_e eDbgLv)
{
    IspMidChData_t *pChData = g_tIspMidHandler[nDevId].pChData[nCh];

    if (!pChData || !pChData->bChEnabled || (eDbgLv > E_CAMERA_DBG_LV_31))
    {
        ISPMID_ERR("[%s] ChData: %p, Level = %d\n", __FUNCTION__, pChData, eDbgLv);
        return 0;
    }

    return (pChData->nDebugLevel & (1 << eDbgLv)) ? 1 : 0;
}

unsigned int CameraIsp_ChDataOpenedCounter(u32 nDevId)
{
    unsigned int nTempCounter = 0;
    unsigned int nTempSerialCh;

    for (nTempSerialCh = 0; nTempSerialCh < ISP_MAX_CHANNEL; nTempSerialCh++)
    {
        if (g_tIspMidHandler[nDevId].pChData[nTempSerialCh] && g_tIspMidHandler[nDevId].pChData[nTempSerialCh]->bChEnabled)
        {
            nTempCounter++;
        }
    }

    return nTempCounter;
}

inline unsigned int CameraIsp_GetVifChBySensorId(unsigned int nSensorId, u32 nWdmaId)
{
    if (g_nIspSkipFuncFlag & 0x1)
    {
        return 0;
    }

    if (IspMid_IsSensorBindExist(nSensorId))
    {
        if (nWdmaId == -1)
        {
            u8 nVifCh = 0, nDevID = 0, nGroupID = 0;

            if (DrvVifSnrPad2GroupId(nSensorId, &nGroupID, NULL) == -1)
            {
                ISPMID_ERR("[%s] Invalid group ID, Sensor ID = 0x%x, nGroupID = 0x%x\n", __FUNCTION__, nSensorId, nGroupID);
            }
            if (DrvVifGroup2DevId(nGroupID, &nDevID) == -1)
            {
                ISPMID_ERR("[%s] Invalid Device ID, nGroupID = 0x%x, nDevID = 0x%x\n", __FUNCTION__, nGroupID, nDevID);
            }
            if (DrvVifDev2ChnId(nDevID, &nVifCh) == -1)
            {
                ISPMID_ERR("[%s] Invalid VifCh ID, nDevID = 0x%x, nVifCh = 0x%x\n", __FUNCTION__, nDevID, nVifCh);
            }
            return nVifCh;
        }
        else
        {
            MS_U32 nVifCh;

            DrvVifGetVifChnByPipe(nWdmaId, &nVifCh);
            return nVifCh;
        }
    }

    return -1;
}

inline unsigned int CameraIsp_GetMappingVifCh(IspMidChData_t *pChData)
{
    if (pChData)
    {
        if (pChData->nIspChWdmaID != -1)
        {
            return pChData->nIspChWdmaID;
        }
        else
        {
            return CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);
        }
    }

    return -1;
}

inline unsigned int CameraIsp_GetVifHdrChOffset(void)
{
    return DrvIspVifGetHdrChOffset();
}

inline unsigned int CameraIsp_VifCh2IspPipe(IspMidChData_t *pChData)
{
    if (pChData && IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE))
    {
        return DrvIspGetYuvPipeId();
    }

    return 0;
}

inline u32 CameraIsp_GetNextAfifoId(ISP_DRV_HANDLE hIsp, u32 nCurChOpenCnt, u32 nPreAfifoId)
{
    if (nCurChOpenCnt == 2)
    {
        return nPreAfifoId ? 0 : 1;
    }

    return nPreAfifoId ? 1 : 0;
}

u32 CameraIsp_GetIspChByAfifoId(u32 nDevId, u32 *pAfifoId, u32 nCurChOpenCnt)
{
    u32 nIspCh;
    u32 nSensorId = 0, nVifCh;
    u8 nGroupID = 0, nDevID, nPlaneID;

    nVifCh = (*pAfifoId) ? 4 : 0;
    nDevID = DrvVifChnId2DevId(nVifCh);
    DrvVifDev2GroupId(nDevID, &nGroupID);
    DrvVifGetDev2SnrPadId(nGroupID, nDevID, (u8 *)&nSensorId, &nPlaneID);

    for (nIspCh = 0; nIspCh < ISP_MAX_CHANNEL; nIspCh++)
    {
        if (g_tIspMidHandler[nDevId].pChData[nIspCh] && g_tIspMidHandler[nDevId].pChData[nIspCh]->bChEnabled)
        {
            if (nCurChOpenCnt <= 1)
            {
                if (nCurChOpenCnt == 1)
                {
                    *pAfifoId = CameraIsp_GetVifChBySensorId(g_tIspMidHandler[nDevId].pChData[nIspCh]->nSensorID, g_tIspMidHandler[nDevId].pChData[nIspCh]->nIspChWdmaID) ? 1 : 0;
                }
                return nIspCh;
            }
            else if (g_tIspMidHandler[nDevId].pChData[nIspCh]->nSensorID == nSensorId)
            {
                return nIspCh;
            }
        }
    }

    ISPMID_ERR("[%s] Can't find correct channel ID(%d) by AFIFO(%d)\n", __FUNCTION__, nIspCh, *pAfifoId);

    return 0;
}

inline u32 CameraIsp_CleanIspCmdqCtxRingBuf(u32 nDevId, IspMidChData_t *pChData)
{
    u32 nCh;

    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
    {
        CameraIspCmdqBuffer_CleanCmdq(pChData, 0);
        ISPMID_DBG("[P0M:%d]\n", DrvIspGetIspInputMask(DrvIspGetHandle(nDevId), 0));
        IspFrameCtxtRingBufFlush(g_tIspMidHandler[nDevId].hProcFrameQueue[0]);

        for (nCh = 0; nCh < ISP_MAX_CHANNEL; nCh++)
        {
            if (g_tIspMidHandler[nDevId].pChData[nCh] && g_tIspMidHandler[nDevId].pChData[nCh]->bChEnabled)
            {
                if (g_tIspMidHandler[nDevId].pChData[nCh]->hHwStatisticsBufPoolHandler)
                {
                    BufPoolFlush(g_tIspMidHandler[nDevId].pChData[nCh]->hHwStatisticsBufPoolHandler);
                }
                if (g_tIspMidHandler[nDevId].pChData[nCh]->hMload)
                {
                    IspMLoadFreeFrame(g_tIspMidHandler[nDevId].pChData[nCh]->hMload, 8);
                }
            }
        }
    }

    return 0;
}

int CameraIsp_CheckOpenAttrParamValid(CameraOpenAttr_t *pOpenAttr)
{
    int nRet = 0;
    u32 nLimitWidth = 0;

    if (pOpenAttr->nSerialCh > ISP_MAX_CHANNEL)
    {
        nRet = -1;
    }

    if (IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL) && !pOpenAttr->tRdmaY2bCfg.bY2bEnable)
    {
        pOpenAttr->n3DNRLevel = 0;
        pOpenAttr->eRotationType = E_CAMERA_ROTATION_OFF;
    }

    pOpenAttr->n3DNRLevel = (pOpenAttr->n3DNRLevel > 7) ? 0 : pOpenAttr->n3DNRLevel;
    pOpenAttr->eRotationType = (pOpenAttr->eRotationType > E_CAMERA_ROTATION_270_MIRROR) ? E_CAMERA_ROTATION_OFF : pOpenAttr->eRotationType;

    if (!DrvIspCheckLineBufferCapability(pOpenAttr->nCropWidth, &nLimitWidth))
    {
        ISPMID_ERR("[%s] Crop Width(%d) can't be larger than maximum line buffer width(%d)\n", __FUNCTION__, pOpenAttr->nCropWidth, nLimitWidth);
        nRet = -1;
    }

    if (!DrvIspCheckRotationCapability((IspRotationType_e)pOpenAttr->eRotationType))
    {
        ISPMID_ERR("[%s] Can't support rotation type: %d\n", __FUNCTION__, pOpenAttr->eRotationType);
        nRet = -1;
    }

    if (DrvIsp3DnrRotEngineIsTrue((IspRotationType_e)pOpenAttr->eRotationType) && IspMid_IsDspMode(pOpenAttr->eMode))
    {
        ISPMID_ERR("[%s] DSP mode don't support Rotation, RotType = %d, Mode = %d\n", __FUNCTION__, pOpenAttr->eRotationType, pOpenAttr->eMode);
        nRet = -1;
    }

    if (!DrvIspCheckHdrCapability() && IspMid_IsEnableHdrPipe(pOpenAttr->eMode))
    {
        ISPMID_ERR("[%s] Can't support HDR mode, eMode = %d\n", __FUNCTION__, pOpenAttr->eMode);
        nRet = -1;
    }

    if ((pOpenAttr->eHdrType == eCameraHDRType_EMB) && IspMid_IsEnableHdrPipe(pOpenAttr->eMode))
    {
        ISPMID_ERR("[%s] HDR embedded type must be run non-HDR mode only. eHdrType = %d, eMode = %d\n", __FUNCTION__, pOpenAttr->eHdrType, pOpenAttr->eMode);
        nRet = -1;
    }

    if ((pOpenAttr->nCropWidth < 16) || (pOpenAttr->nCropHeight < 16))
    {
        ISPMID_ERR("[%s] Isp crop W/H over spec\n", __FUNCTION__);
        nRet = -1;
    }

    if ((pOpenAttr->eMode == eRealTimeMultiCam) && IspMid_IsHdrType(pOpenAttr->eHdrType))
    {
        ISPMID_ERR("[%s] Can't support HDR mode in multi-cam realtime mode. eHdrType = %d, eMode = %d\n", __FUNCTION__, pOpenAttr->eHdrType, pOpenAttr->eMode);
        nRet = -1;
    }

    return nRet;
}

inline void CameraIspFPGA_LoadRegister(CameraOpenAttr_t *pOpenAttr)
{
}

int CameraCreateIspInstance(CameraCreate_t *pstCreateCfg)
{
    int nRet = 0;
    IspMidChData_t *pChData = NULL;
    u32 nIqfileIndex = 0;
    u32 nDevId = pstCreateCfg->nDevId;
    u32 nSerialCh = pstCreateCfg->nIspCh;
    u32 nVifCh;
    SensorShutterInfo_t tSnrShutterInfo = {.length = 0, .max = 333333333, .min = 30556, .step = 30556};
    u32 u32SnrGainMinInfo = 0;
    u32 u32SnrGainMaxInfo = 0;
    u32 u32IspGainMax = 0x3FFFF;
    u32 u32SnrFPSInfo = 30;

    if ((nDevId >= ISP_DEV_MAX) || (nSerialCh >= ISP_MAX_CHANNEL))
    {
        ISPMID_ERR("[%s] Error! nDevId = %d, nSerialCh = %d\n", __FUNCTION__, pstCreateCfg->nDevId, pstCreateCfg->nIspCh);
        return -1;
    }

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    ISPMID_DBG("===== [%s] nDevId = %d, nSerialCh = %d, nSensorId = 0x%x\n", __FUNCTION__, nDevId, nSerialCh, pstCreateCfg->nSensorId);

    if (!g_tIspMidHandler[nDevId].pChData[nSerialCh])
    {
        pChData = (IspMidChData_t *)CamOsMemAlloc(sizeof(IspMidChData_t));
        if (!pChData)
        {
            ISPMID_ERR("[%s] allocate ISP channel data failed!\n", __FUNCTION__);
            CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
            return -1;
        }
        memset(pChData, 0, sizeof(IspMidChData_t));
        g_tIspMidHandler[nDevId].pChData[nSerialCh] = pChData;
    }

    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
    pChData->nDevId = nDevId;
    pChData->nSensorID = pstCreateCfg->nSensorId;

    nIqfileIndex = IspMid_IsSensorBindExist(pChData->nSensorID) ? pChData->nSensorID : 0;
    if (CameraIspAlgo_LoadIQFile(nIqfileIndex, &pChData->sIspCfgDbgHnd) || (g_nIspSkipFuncFlag & 0x4000))
    {
        pChData->nCtrlFlag = 0;
        pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.r_gain = 0x400;
        pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.gr_gain = 0x400;
        pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.gb_gain = 0x400;
        pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.b_gain = 0x400;
        pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_p0 = 0x400;
        pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_p1 = 0x400;
        pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_post = 0x400;
        pChData->tAe.tAeOutput.SensorGain = 0x400;
        pChData->tAe.tAeOutput.Shutter = 8333;
        pChData->tAe.tAeOutput.IspGain = 0x400;
        pChData->tAe.tAeOutput.SensorGainHDR = 0x400;
        pChData->tAe.tAeOutput.ShutterHDR = 300;
        pChData->tAe.tAeOutput.IspGainHDR = 0x400;
        pChData->tAwb.tAwbOutput.tGain.nRgain = 0x400;
        pChData->tAwb.tAwbOutput.tGain.nBgain = 0x400;
        pChData->tAwb.tAwbOutput.tGain.nGrgain = 0x400;
        pChData->tAwb.tAwbOutput.tGain.nGbgain = 0x400;
        ISPMID_ERR("[%s] Load IQ File Fail !\n", __FUNCTION__);
    }

    pChData->nIspChWdmaID = -1;
    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    if (IspMid_IsSensorBindExist(pChData->nSensorID))
    {
        if (DrvSensorGetPlaneInfoByChn(nVifCh, &pChData->tSrInfo) || DrvSensorGetShutterInfo(nVifCh, &tSnrShutterInfo) || DrvSensorGetAEMinMaxGain(nVifCh, &u32SnrGainMinInfo, &u32SnrGainMaxInfo) || DrvSensorGetFPS(pChData->nSensorID, &u32SnrFPSInfo))
        {
            ISPMID_DBG("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
            ISPMID_DBG("[%s] line:%d DrvSensorGetXXX error! nSensorID = %d, nVifCh = %d\n", __FUNCTION__, 17369, pChData->nSensorID, nVifCh);
            nRet = -1;
            goto CameraCreateIspInstance_End;
        }

        if (pChData->tSrInfo.u32ShutterUs == 0)
        {
            pChData->tSrInfo.u32ShutterUs = (tSnrShutterInfo.max + tSnrShutterInfo.min) >> 4;
        }
        if (pChData->tSrInfo.u32SensorGainX1024 == 0)
        {
            pChData->tSrInfo.u32SensorGainX1024 = (u32SnrGainMaxInfo + u32SnrGainMinInfo) >> 4;
        }
    }
    else
    {
        memset(&pChData->tSrInfo, 0, sizeof(pChData->tSrInfo));
    }

    CameraIspAlgo_3A_IQ_Init(pChData, nSerialCh, &tSnrShutterInfo, u32SnrGainMinInfo, u32SnrGainMaxInfo, u32IspGainMax, u32SnrFPSInfo, 1920, 1080, 0x400, 0x400, 0x400);

CameraCreateIspInstance_End:
    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    return nRet;
}

int MhalCameraOpen(u32 nDevId, CameraOpenAttr_t *pOpenAttr)
{
    int nRet = 0;
    IspInOutAttr_t tIspAttr;
    IspMidChData_t *pChData = NULL;
    unsigned int nVifCh = 0;
    unsigned int nPreChDataOpenedCounter = 0;
    SensorShutterInfo_t tSnrShutterInfo = {.length = 0, .max = 333333333, .min = 30556, .step = 30556};
    u32 u32SnrGainMinInfo = 0;
    u32 u32SnrGainMaxInfo = 0;
    u32 u32SnrFPSInfo = 30;
    CameraTimeInfo_t tMhalCameraOpenTimeStart = {0};
    CameraTimeInfo_t tMhalCameraOpenTimeEnd = {0};
    ISP_DRV_HANDLE hIsp = NULL;

    if (!pOpenAttr)
    {
        return -1;
    }

    if ((nDevId >= ISP_DEV_MAX) || (pOpenAttr->nDevId >= ISP_DEV_MAX))
    {
        ISPMID_ERR("[%s] ISP device ID(%d, %d) Error!\n", __FUNCTION__, pOpenAttr->nDevId, nDevId);
        return -1;
    }

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    tMhalCameraOpenTimeStart.nTimeCur = CameraGetCurTime(CAM_OS_TIME_DIFF_US);

    if (CameraIsp_CheckChipCapability(pOpenAttr) != 1)
    {
        ISPMID_ERR("[%s] !!! ISP Resolution Capability FAIL!!! (W,H) = (%d, %d)\n", __FUNCTION__, pOpenAttr->nCropWidth, pOpenAttr->nCropHeight);
        nRet = -1;
        goto MhalCameraOpen_Unlock;
    }

    if (CameraIsp_CheckOpenAttrParamValid(pOpenAttr))
    {
        nRet = -1;
        goto MhalCameraOpen_Unlock;
    }

    pChData = g_tIspMidHandler[nDevId].pChData[pOpenAttr->nSerialCh];
    if (!pChData)
    {
        ISPMID_ERR("[%s] Error! Dev[%d]Channel[%d] instance should be created already!\n", __FUNCTION__, nDevId, pOpenAttr->nSerialCh);

        pChData = (IspMidChData_t *)CamOsMemAlloc(sizeof(IspMidChData_t));
        if (!pChData)
        {
            ISPMID_ERR("[%s] allocate ISP channel data failed!\n", __FUNCTION__);
            nRet = -1;
            goto MhalCameraOpen_Unlock;
        }
        memset(pChData, 0, sizeof(IspMidChData_t));
        pChData->nDevId = pOpenAttr->nDevId;
        g_tIspMidHandler[pOpenAttr->nDevId].pChData[pOpenAttr->nSerialCh] = pChData;
        ISPMID_INFO(KERN_WARNING "ChData Size = %d", sizeof(IspMidChData_t));
    }
    else if (pChData->nDevId != nDevId)
    {
        ISPMID_ERR("[%s] nDevId(%d) is not equal to pChData->nDevId(%d)\n", __FUNCTION__, nDevId, pChData->nDevId);
        nRet = -1;
        goto MhalCameraOpen_Exit;
    }

    pChData->eRunningMode = pOpenAttr->eMode;
    nPreChDataOpenedCounter = CameraIsp_ChDataOpenedCounter(nDevId);

    if ((IspMid_GetCtrlMode(pOpenAttr->eMode) != E_CTRL_FRAME) || (nPreChDataOpenedCounter == 0))
    {
        g_tIspMidHandler[nDevId].pCurMhalCmdQ = NULL;
        g_tIspMidHandler[nDevId].nCmdQBufMode = 0;
        CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
    }

    if (IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL) && (pOpenAttr->tRdmaY2bCfg.bY2bEnable == 1))
    {
        pOpenAttr->ePixelFmt = eCameraPixelFormat_Bayer16BPP;
    }

    if (pChData->bChEnabled && (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME) && ((pChData->tIspAttr.bIsDomainYUV != IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL)) || (pChData->tIspAttr.bRdmaY2bEnable != pOpenAttr->tRdmaY2bCfg.bY2bEnable)))
    {
        _MhalCameraInsideClose(nDevId, pOpenAttr->nSerialCh);
        pChData->nDevId = pOpenAttr->nDevId;
    }

    hIsp = DrvIspGetHandle(pChData->nDevId);

    if (pChData->bChEnabled)
    {
        _CameraIspUnbindVifWdma2IspDevice(pChData->nIspChWdmaID);
    }
    pChData->nIspChWdmaID = IspMid_IsSensorBindExist(pChData->nSensorID) ? pOpenAttr->nWdmaID : -1;
    _CameraIspBindVifWdma2IspDevice(pChData->nIspChWdmaID, pChData->nDevId);

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);

    if (IspMid_IsSensorBindExist(pChData->nSensorID))
    {
        if (DrvSensorGetPlaneInfoByChn(nVifCh, &pChData->tSrInfo) || DrvSensorGetShutterInfo(nVifCh, &tSnrShutterInfo) || DrvSensorGetAEMinMaxGain(nVifCh, &u32SnrGainMinInfo, &u32SnrGainMaxInfo) || DrvSensorGetFPS(pChData->nSensorID, &u32SnrFPSInfo))
        {
            ISPMID_DBG("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!\n");
            ISPMID_DBG("[%s] line:%d DrvSensorGetXXX error! nSensorID = %d, nVifCh = %d\n", __FUNCTION__, 17562, pChData->nSensorID, nVifCh);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (DrvVcmGetAEFNInfo(nVifCh, &pChData->tSrAeFNx10Info) == 0)
        {
            ISPMID_DBG("\n~~~ FN Max=%d, Min=%d, nAEFnDelay=%d ~~~", pChData->tSrAeFNx10Info.max, pChData->tSrAeFNx10Info.min, pChData->tSrAeFNx10Info.nAEFnDelay);
        }
        else
        {
            pChData->tSrAeFNx10Info.min = 0;
            pChData->tSrAeFNx10Info.max = 0;
            pChData->tSrAeFNx10Info.nAEFnDelay = 0;
        }

        ISPMID_INFO(KERN_WARNING "SrInfo: PadId=%d, W=%d, H=%d, MaxF=%d, MinF=%d\n", pChData->tSrInfo.nSNRPadID, pChData->tSrInfo.nWidth, pChData->tSrInfo.nHeight, pChData->tSrInfo.nMaxFps, pChData->tSrInfo.nMinFps);
        ISPMID_INFO(KERN_WARNING "SrInfo: Bayer=%d, RgbIr=%d, DataPre=%d, Shutter=%d, Gain=%d, CGain=%d\n", pChData->tSrInfo.eBayerID, pChData->tSrInfo.eRGBIRID, pChData->tSrInfo.eDataPrec, pChData->tSrInfo.u32ShutterUs, pChData->tSrInfo.u32SensorGainX1024, pChData->tSrInfo.u32CompGain);
        ISPMID_INFO(KERN_WARNING "SrInfo: YuvOrder=%d, RgbOrYuv=%d\n", pChData->tSrInfo.eYuvOder, pChData->tSrInfo.u8RgbOrYuv);
        ISPMID_INFO(KERN_WARNING "Shutter: Max=%d, Min=%d, Step=%d\n", tSnrShutterInfo.max / 1000, tSnrShutterInfo.min / 1000, tSnrShutterInfo.step);
        ISPMID_INFO(KERN_WARNING "Gain: Min=%d, Max=%d, Fps=%d\n", u32SnrGainMinInfo, u32SnrGainMaxInfo, u32SnrFPSInfo);

        if (pChData->tSrInfo.u32ShutterUs == 0)
        {
            pChData->tSrInfo.u32ShutterUs = (tSnrShutterInfo.max + tSnrShutterInfo.min) >> 4;
        }
        if (pChData->tSrInfo.u32SensorGainX1024 == 0)
        {
            pChData->tSrInfo.u32SensorGainX1024 = (u32SnrGainMaxInfo + u32SnrGainMinInfo) >> 4;
        }
    }
    else
    {
        memset(&pChData->tSrInfo, 0, sizeof(pChData->tSrInfo));
        pChData->tSrInfo.u32ShutterUs = 13985;
        pChData->tSrInfo.u32SensorGainX1024 = 8192;
    }

    if (g_nIspSkipFuncFlag & 0x4)
    {
        pOpenAttr->u8ForceIspSclAckEnable = 1;
    }
    if (IspmidLogFlagEnabled(0x10))
    {
        pOpenAttr->u8ForceIspSclAckEnable = IspmidLogFlagEnabled(0x20);
    }
    if (g_u32IspmidBayerId != -1)
    {
        pOpenAttr->eBayerID = g_u32IspmidBayerId;
    }

    if ((IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_SINGLE) || (pChData->bChEnabled && (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)) || (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_MULTI))
    {
        u32 u32ShadowDisableTimeOut = 0;

        if (!(DrvIspVifGetInputMask(hIsp) & 0x1) || (!(DrvIspVifGetInputMask(hIsp) & 0x2) && IspMid_IsHdrType(pOpenAttr->eHdrType)))
        {
            ISPMID_DBG("------[%s] Warning : VifMask(0x%x) config may NOT correct !!!!!! ------\n", __FUNCTION__, DrvIspVifGetInputMask(hIsp));
            u32ShadowDisableTimeOut = 30;
        }

        if (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_MULTI)
        {
            if (!(DrvIspVifGetInputMask(hIsp) & 0x10))
            {
                u32ShadowDisableTimeOut = 30;
            }
            DrvIspSetIspInputMask(hIsp, 0, 1, 0, u32ShadowDisableTimeOut);
        }
        else
        {
            unsigned int uTemp1, uTemp2;

            CameraIspCmdqBuffer_CleanCmdq(pChData, (nPreChDataOpenedCounter == 1) ? 0 : 0xFF);
            CameraIspCmdqBuffer_DeInit(pChData, (nPreChDataOpenedCounter == 1) ? 0 : 0xFF);
            CameraIsp_MaskIspInput(pOpenAttr->nDevId, eRealTimeModeHDR, 0, 1);
            uTemp2 = DrvIspSetIspInputMask(hIsp, 1, 1, 0, u32ShadowDisableTimeOut);
            uTemp1 = DrvIspSetIspInputMask(hIsp, 0, 1, 0, u32ShadowDisableTimeOut);
            ISPMID_DBG("[IspMask:%d,%d]\n", uTemp1, uTemp2);
        }
    }

    ISPMID_DBG("\n===== [%s][0] begin ===== VifMask : %x, AckTie : %d\n", __FUNCTION__, DrvIspVifGetInputMask(hIsp), pOpenAttr->u8ForceIspSclAckEnable);
    ISPMID_DBG("DevId = %d, Ch= %d, SNR ID: 0x%x, VifCh = 0x%x, WdmaID = 0x%x, PreOpen = %d\n", pOpenAttr->nDevId, pOpenAttr->nSerialCh, pChData->nSensorID, nVifCh, pOpenAttr->nWdmaID, nPreChDataOpenedCounter);
    ISPMID_DBG("3DNR = %d, Rotation = %d\n", pOpenAttr->n3DNRLevel, pOpenAttr->eRotationType);
    ISPMID_DBG("(W, H): (%d, %d)\n", pOpenAttr->nCropWidth, pOpenAttr->nCropHeight);
    ISPMID_DBG("PixelFmt: %d, BayerID: %d, YuvOrder: %d, RdmaY2b: %d\n", pOpenAttr->ePixelFmt, pOpenAttr->eBayerID, pOpenAttr->eYuvOrder, pOpenAttr->tRdmaY2bCfg.bY2bEnable);
    ISPMID_DBG("Mode: %d, HdrType: %d\n", pOpenAttr->eMode, pOpenAttr->eHdrType);

    if (pChData->bChEnabled)
    {
        ISPMID_DBG("=== Reopen Dev[%d] ch[%d] ===\n", pOpenAttr->nDevId, pOpenAttr->nSerialCh);

        if (!CameraIsp_VifCh2IspPipe(pChData))
        {
            if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
            {
                CameraIspCmdqBuffer_CleanCmdq(pChData, (nPreChDataOpenedCounter == 1) ? 0 : 0xFF);
                CameraIspCmdqBuffer_DeInit(pChData, (nPreChDataOpenedCounter == 1) ? 0 : 0xFF);
                CameraIsp_HdrPipeDeInit(CameraIsp_VifCh2IspPipe(pChData), pChData);
            }
            else if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
            {
                CameraIsp_CleanIspCmdqCtxRingBuf(pOpenAttr->nDevId, pChData);
                CameraIspCmdqBuffer_DeInit(pChData, 0);
                CameraCmdqReleaseCmdqService(nDevId);
            }
            else
            {
                if (IspmidLogFlagEnabled(0x100) && !IspmidLogFlagEnabled(0x200))
                {
                    CameraIspCmdqBuffer_DeInit(pChData, 0);
                    ISPMID_DBG("[%s]CameraIspCmdqBuffer_DeInit..\n", __FUNCTION__);
                }

                if (pChData->tDbgInfo.nStatistBufGetCnt != pChData->tDbgInfo.nStatistBufPutCnt)
                {
                    BufPoolFlush(pChData->hHwStatisticsBufPoolHandler);
                    IspMLoadFreeFrame(pChData->hMload, 8);
                    ISPMID_INFO(KERN_WARNING "[%s] Warning: [%d][%d] process is NOT finished, BufCnt = (%d, %d) ======\n", __FUNCTION__, pOpenAttr->nDevId, pOpenAttr->nSerialCh, pChData->tDbgInfo.nStatistBufGetCnt, pChData->tDbgInfo.nStatistBufPutCnt);
                }
            }

            CameraIsp_WorkQueueFlush(pChData, ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI) || (nPreChDataOpenedCounter == 1)) ? 0 : 0xFF, 1);
        }
    }
    else
    {
        u32 nChMap;

        if (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_MULTI)
        {
            CameraIsp_CleanIspCmdqCtxRingBuf(pOpenAttr->nDevId, pChData);
            CameraIspCmdqBuffer_DeInit(pChData, 0);
            CameraCmdqReleaseCmdqService(nDevId);
        }

        if (CameraIsp_WorkQueueInit(pChData, nPreChDataOpenedCounter))
        {
            ISPMID_ERR("%s, line:%d CameraIsp_WorkQueueInit error!\n", __FUNCTION__, 17842);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (pOpenAttr->ptMemAlloc)
        {
            ISPMID_INFO(KERN_WARNING "~~~[%s] New ptMemAlloc = 0x%x~~~\n", __FUNCTION__, (u32)pOpenAttr->ptMemAlloc);
            g_tIspMidHandler[pChData->nDevId].tMemAlloc = *(CameraMemAlloctor_t *)pOpenAttr->ptMemAlloc;
        }

        nChMap = DrvIspGetDebugFenceID(hIsp, 7) | (1 << pOpenAttr->nSerialCh);
        DrvIspSetDebugFenceID(hIsp, 7, nChMap);
    }

    pChData->nReOpenedFenceId = g_tIspMidHandler[pChData->nDevId].nReOpenedFenceId++;
    pChData->tDbgInfo.nStatistBufGetCnt = 0;
    pChData->tDbgInfo.nStatistBufPutCnt = 0;

    CameraIsp_EnableIspRegShadow(nDevId, pOpenAttr->eMode, 0, 0);

    if (IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
    {
        pOpenAttr->n3DNRLevel = 0;
        CameraIsp_InitChannelFmt(pOpenAttr, pChData);
        CameraIsp_InitIspAttribute(pOpenAttr, pChData, &tIspAttr);

        if (!CameraIsp_VifCh2IspPipe(pChData))
        {
            DrvIspSetDebugFenceID(hIsp, 6, IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_FRAME);
            CameraIsp_RegisterCallbackAPI(pChData);
        }

        if (nPreChDataOpenedCounter == 0)
        {
            DrvIspPowerOn(pChData->nDevId, hIsp, IspMid_GetCtrlMode(pChData->eRunningMode));
        }

        if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) || (g_nIspSkipFuncFlag & 0x80))
        {
            DrvIspApplyIspBypassMode(hIsp);
            Camera3DNR_Enable(nDevId, pChData->n3DnrLevel, pChData->b3DnrBypass);
            DrvIspInOutModeConfig(hIsp, &pChData->tIspAttr, 0, 0);
            CameraIspAlgo_IQ_SizeConfig(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            CameraIsp_HdrPipeInit(CameraIsp_VifCh2IspPipe(pChData), pOpenAttr, pChData, &pChData->tIspAttr);
        }

        ISPMID_INFO(KERN_WARNING "nFlagCus3A = 0x%x\n", g_tIspMidHandler[pChData->nDevId].nFlagCus3A[pOpenAttr->nSerialCh]);
        pChData->nFlagCus3A = 0;
        CameraIspSetCus3ABypass(nDevId, pOpenAttr->nSerialCh, 7, 1);

        if (!(pChData->nCtrlFlag & 0xA))
        {
            g_tIspMidHandler[pChData->nDevId].nCurSerialCh = pOpenAttr->nSerialCh;
            pChData->bChEnabled = 1;
            ISPMID_DBG("[%s] ISP bypass mode\n", __FUNCTION__);
            nRet = 0;
            goto MhalCameraOpen_Exit;
        }
    }
    else
    {
        DrvIspSetDebugFenceID(hIsp, 6, IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_FRAME);
    }

    if (pChData->bChEnabled)
    {
        if (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_SINGLE)
        {
            Camera3DNR_DeInit(pChData);
            CameraIspAlgo_WDR_DeInit(pChData);
        }
        Camera3DNR_ReleaseBuffer(pChData, 1, 1);
        CameraIspAlgo_WDR_ReleaseBuffer(pChData);
        CameraIspAlgo_3A_ConfigBackup(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
        CameraIsp_EnableChannel3A(pChData->nDevId, pOpenAttr->nSerialCh, 0);

        if (IspMid_GetCtrlMode(pOpenAttr->eMode) == E_CTRL_REALTIME_SINGLE)
        {
            DrvIspPowerOff(pChData->nDevId, hIsp, IspMid_GetCtrlMode(pChData->eRunningMode));
            CameraIspAlgo_3A_StatisticDeInit(pChData);
            DrvIspExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 1);
            CameraIsp_HdrPipeReleaseBuffer(CameraIsp_VifCh2IspPipe(pChData), pChData);
            if (pChData->nCtrlFlag & 0x73)
            {
                DrvIspResetHwStatisticsBufferAddr(hIsp);
            }
        }
        else
        {
            pChData->nCntDrop3A = 1;
            ISPMID_INFO(KERN_WARNING "[%d] Set 3A drop count = %d\n", pOpenAttr->nSerialCh, pChData->nCntDrop3A);
        }

        if (IspMid_IsSensorBindExist(pChData->nSensorID))
        {
            pChData->tAe.tAeOutput.Shutter = pChData->tSrInfo.u32ShutterUs;
            pChData->tAe.tAeOutput.SensorGain = pChData->tSrInfo.u32SensorGainX1024;
            pChData->tAe.tAeOutput.ShutterHDR = pChData->tSrInfo.u32ShutterUs;
            pChData->tAe.tAeOutput.SensorGainHDR = pChData->tSrInfo.u32SensorGainX1024;
            CameraIspAlgo_DoHdrLinearAeConversion(nVifCh, pOpenAttr->eMode, pChData, &tSnrShutterInfo, u32SnrGainMinInfo, u32SnrGainMaxInfo);
        }

        if (pChData->nCtrlFlag & 0x70)
        {
            CameraIsp_ReopenEvent(pChData->nDevId, pOpenAttr->nSerialCh);
        }

        DrvAlgo_IF_IQ_ForceTrigIQ(pChData->tIq[pChData->ntIq_active_index].hIq, IQ_PA_ALL, 0);
    }
    else
    {
        if ((IspMid_GetCtrlMode(pOpenAttr->eMode) != E_CTRL_REALTIME_SINGLE) && IspMid_IsPreRotMode((IspRotationType_e)pOpenAttr->eRotationType))
        {
            pChData->nCntDrop3A = 1;
        }
    }

    if (!IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
    {
        CameraIsp_InitChannelFmt(pOpenAttr, pChData);
        CameraIsp_InitIspAttribute(pOpenAttr, pChData, &tIspAttr);
    }

    CameraIspEnableChannelInject3AMode(pChData->nDevId, pOpenAttr->nSerialCh, g_tIspMidHandler[pChData->nDevId].bInject3AEn[pOpenAttr->nSerialCh]);
    CameraIsp_EnableChannel3A(pChData->nDevId, pOpenAttr->nSerialCh, g_tIspMidHandler[pChData->nDevId].nFlagCus3A[pOpenAttr->nSerialCh]);

    ISPMID_DBG("ShutDelay= %d, GainDelay= %d\n", pChData->tSrInfo.nAEShutterDelay, pChData->tSrInfo.nAEGainDelay);
    ISPMID_DBG("nCtrlFlag = 0x%x, nFlagCus3A = 0x%x, bInject3AEn = %d, SkipDo3A = %d-\n", pChData->nCtrlFlag, pChData->nFlagCus3A, pChData->bInject3AEn, 3);

    if ((pChData->nCtrlFlag & 0x10) && ((pChData->tIspAttr.u16IQWidth < 320) || (pChData->tIspAttr.u16IQHeight < 256)))
    {
        ISPMID_DBG("[%s] AE Size over spec.\n", __FUNCTION__);
        nRet = -1;
        goto MhalCameraOpen_Exit;
    }

    if (!pChData->bChEnabled)
    {
        if ((pChData->nCtrlFlag & 0x73) && CameraIsp_StatisticsAllocateBuffer(pOpenAttr, pChData))
        {
            ISPMID_DBG("%s, line:%d StatisticsAllocateBuffer error!\n", __FUNCTION__, 18078);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (CameraMload_Init(pOpenAttr, pChData))
        {
            ISPMID_DBG("%s, line:%d CameraMload_Init error!\n", __FUNCTION__, 18092);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (!pChData->sIspCfgDbgHnd || (g_nIspSkipFuncFlag & 0x4000))
        {
            pChData->nCtrlFlag = 0;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.r_gain = 0x400;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.gr_gain = 0x400;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.gb_gain = 0x400;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg.b_gain = 0x400;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_p0 = 0x400;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_p1 = 0x400;
            pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.isp_gain_post = 0x400;
            pChData->tAe.tAeOutput.Shutter = 5000;
            pChData->tAe.tAeOutput.SensorGain = 3072;
            pChData->tAe.tAeOutput.IspGain = 1024;
            pChData->tAe.tAeOutput.SensorGainHDR = 3072;
            pChData->tAe.tAeOutput.ShutterHDR = 500;
            pChData->tAe.tAeOutput.IspGainHDR = 1024;
            pChData->tAwb.tAwbOutput.tGain.nRgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nBgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nGrgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nGbgain = 1024;
            ISPMID_ERR("\nCameraIspAlgo_LoadIQFile FAIL !!!!!! Line: %d", 18121);
        }
        else
        {
            if ((pChData->nCtrlFlag & 0x10) && !IspmidLogFlagEnabled(0x1000))
            {
                CameraIsp_TriggerAlgoEvent(pChData->nDevId, pOpenAttr->nSerialCh, E_ALGO_TYPE_AE, 1);
            }
            if ((pChData->nCtrlFlag & 0x20) && !IspmidLogFlagEnabled(0x2000))
            {
                CameraIsp_TriggerAlgoEvent(pChData->nDevId, pOpenAttr->nSerialCh, E_ALGO_TYPE_AWB, 1);
            }
            if ((pChData->nCtrlFlag & 0x40) && !IspmidLogFlagEnabled(0x4000))
            {
                CameraIsp_TriggerAlgoEvent(pChData->nDevId, pOpenAttr->nSerialCh, E_ALGO_TYPE_AF, 1);
            }
        }
    }

    if (!IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
    {
        if (CameraIspAlgo_WDR_AllocateBuffer(pOpenAttr, pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight))
        {
            ISPMID_DBG("%s, line:%d CameraIspAlgo_WDR_AllocateBuffer error!\n", __FUNCTION__, 18213);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (Camera3DNR_AllocateBuffer(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pOpenAttr->ptMemAlloc, pChData->n3DnrLevel))
        {
            ISPMID_ERR("[%s] line: %d Camera3DNR_AllocateBuffer Error!!!!!\n", __FUNCTION__, 18229);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) || (g_nIspSkipFuncFlag & 0x80))
        {
            CameraIspAlgo_3A_ConfigCheck(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            CameraIspAlgo_3A_ConfigRestore(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            CameraIspAlgo_3A_IQ_Config(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            CameraIspAlgo_IQ_SizeConfig(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            DrvIspLogGamma16to12Enable(hIsp, 0, pChData->tIspAttr.bGamma16to12Enable);
            DrvIspLogGamma16to12Enable(hIsp, 1, pChData->tIspAttr.bGamma16to12Enable);
            DrvIspInOutModeConfig(hIsp, &pChData->tIspAttr, 0, 0);

            if (CameraIsp_HdrPipeAllocateBuffer(CameraIsp_VifCh2IspPipe(pChData), pOpenAttr, pChData, &pChData->tIspAttr))
            {
                ISPMID_ERR("[%s] line: %d CameraIsp_HdrPipeAllocateBuffer Error!!!!!\n", __FUNCTION__, 18267);
                nRet = -1;
                goto MhalCameraOpen_Exit;
            }
            CameraIsp_HdrPipeInit(CameraIsp_VifCh2IspPipe(pChData), pOpenAttr, pChData, &pChData->tIspAttr);
        }
        else if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI) && (nPreChDataOpenedCounter == 0))
        {
            DrvIspRawStorePipeDisable(hIsp, 0);
            DrvIspRawFetchPipeDisable(hIsp, 0);
        }
        else if (g_nIspSkipFuncFlag & 0x400)
        {
            CameraIsp_HdrPipeAllocateBuffer(CameraIsp_VifCh2IspPipe(pChData), pOpenAttr, pChData, &pChData->tIspAttr);
        }
        else
        {
            CameraIspAlgo_3A_ConfigCheck(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            CameraIspAlgo_3A_ConfigRestore(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
        }

        CameraIsp_RegisterCallbackAPI(pChData);

        if ((IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_FRAME) || (nPreChDataOpenedCounter == 0))
        {
            DrvIspPowerOn(pChData->nDevId, hIsp, IspMid_GetCtrlMode(pChData->eRunningMode));
            if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
            {
                CameraIspAlgo_WDR_Init(pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);
            }
        }
    }

    g_tIspMidHandler[pChData->nDevId].nCurSerialCh = pOpenAttr->nSerialCh;
    pChData->bChEnabled = 1;

    DrvAlgo_IF_IQ_ForceTrigIQ(pChData->tIq[pChData->ntIq_active_index].hIq, IQ_PA_ALL, 0);
    CameraIspAlgo_DoIq(pChData, NULL, 1);
    CameraISP_UpdateIqShdPerFrame(pChData);
    CameraIspAlgo_RefreshIqGainData(pChData);

    ISPMID_INFO(KERN_WARNING "[Ch%d]tAeOutput: sh=%d, sg=%d, dg=%d\n", pOpenAttr->nSerialCh, pChData->tAe.tAeOutput.Shutter, pChData->tAe.tAeOutput.SensorGain, pChData->tAe.tAeOutput.IspGain);

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) || (g_nIspSkipFuncFlag & 0x80))
    {
        _CameraIsp_ApplyIQ(&g_tIspMidHandler[pChData->nDevId], pOpenAttr->nSerialCh, eCameraIqGroup0_FS, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
        DrvIspClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_MLOAD_DONE);
        CameraIsp_AddDGainWorkQueue(pOpenAttr->nSerialCh, pChData, 0, 0, eCameraIqGroup0_FS);
        IspMidWorkExecute(&pChData->tIspMidWorkQ, 0, ISPMID_WORK_PARAM_TYPE_3A, 1, 0);
    }

    if ((pChData->nCtrlFlag & 0x10) && !(pChData->nFlagCus3A & 0x2))
    {
        CameraIsp_AddSensorShutterGainWorkQueue(pOpenAttr->nSerialCh, nVifCh, pChData, 0, 0, 0);
        IspMidWorkExecute(&pChData->tIspMidWorkQ, 0, ISPMID_WORK_PARAM_TYPE_SENSOR, 1, 0);
    }

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_FRAME) || (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI))
    {
        CameraIsp_AddIqShadowWorkQueue(pOpenAttr->nSerialCh, pChData, 1, 0, eCameraIqGroup0_FS);
        CameraIsp_AddDGainWorkQueue(pOpenAttr->nSerialCh, pChData, 1, 0, eCameraIqGroup0_FS);
    }

    if (!IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL) && (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE))
    {
        Camera3DNR_Enable(nDevId, 0, 0);
        Camera3DNR_SoftwareResetFor1stFrame(nDevId, 0);
        Camera3DNR_Init(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pChData->n3DnrLevel);
        Camera3DNR_SoftwareResetFor1stFrame(nDevId, pChData->n3DnrLevel);
        Camera3DNR_Enable(nDevId, pChData->n3DnrLevel, pChData->b3DnrBypass);
    }

MhalCameraOpen_Exit:
    if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE)
    {
        CameraIsp_EnableIspRegShadow(nDevId, pOpenAttr->eMode, 0, 1);
    }

    if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) || (g_nIspSkipFuncFlag & 0x80))
    {
        CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, CameraIsp_VifCh2IspPipe(pChData), 0);
    }

    if (nRet)
    {
        ISPMID_DBG("\n------======[Isp_CameraOpen] Warning: Ch:%d open is FAILED======------", pOpenAttr->nSerialCh);
        _MhalCameraInsideClose(nDevId, pOpenAttr->nSerialCh);
        g_tIspMidHandler[pOpenAttr->nDevId].pChData[pOpenAttr->nSerialCh] = NULL;
        CamOsMemRelease(pChData);
        nRet = -1;
    }
    else if (!CameraIsp_VifCh2IspPipe(pChData))
    {
        if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) || (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI))
        {
            CameraCmdqGetCmdqService(nDevId);
        }
        CameraIspCmdqBuffer_Init(pOpenAttr, pChData);

        if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
        {
            u32 nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter(nDevId);
            u32 nSerialCh = pOpenAttr->nSerialCh;

            g_tIspMidHandler[nDevId].pCurMhalCmdQ = NULL;
            g_tIspMidHandler[nDevId].nCmdQBufMode = 1;
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);

            if (g_tIspMidHandler[nDevId].nCmdQBufMode == 1)
            {
                if (CameraIspCmdqBuffer_GetNextWrBufPtr(pChData) == 0)
                {
                    g_tIspMidHandler[nDevId].nCurAfifoId = nVifCh ? 1 : 0;
                    DrvIspVifVcMux2PipeSelect(hIsp, 0, 1, g_tIspMidHandler[nDevId].nCurAfifoId);
                    CameraContextSwitchIspPipeActive(nSerialCh, pChData, pChData->nFrameCount);
                    CameraIsp_MaskIspInput(nDevId, pChData->eRunningMode, CameraIsp_VifCh2IspPipe(pChData), 0);
                    CameraIspCmdqBuffer_FinishBufferWrite(pChData);
                    ISPMID_INFO(KERN_WARNING "==[Open][Cnt%d][Ch%d][Afifo%d] Kick 1st frame SUCCESS==\n", nCurChDataOpenedCounter, nSerialCh, g_tIspMidHandler[nDevId].nCurAfifoId);
                }
                else
                {
                    ISPMID_ERR("[%s][%d][%d] Isp cmdq get next write buffer pointer failed\n", __FUNCTION__, nDevId, nSerialCh);
                }
            }
        }
    }

MhalCameraOpen_Unlock:
    CameraTimeDiff(&tMhalCameraOpenTimeStart, &tMhalCameraOpenTimeEnd, CAM_OS_TIME_DIFF_US);
    ISPMID_DBG("[%s] Finished(%d) =========\n", __FUNCTION__, tMhalCameraOpenTimeEnd.nTimeDiffCur);

    CamOsMutexUnlock(&g_tIspMidHandler[pOpenAttr->nDevId].tGlobalLock);

    return nRet;
}

int MhalCameraClose(u32 nDevId, u32 nSerialCh)
{
    IspMidChData_t *pChData;
    ISP_DRV_HANDLE hIsp = DrvIspGetHandle(nDevId);
    unsigned int nCurChDataOpenedCounter;
    int nRet = 0;

    if (nDevId >= ISP_DEV_MAX)
    {
        return -1;
    }

    CamOsMutexLock(&g_tIspMidHandler[nDevId].tGlobalLock);

    ISPMID_DBG("\n===== %s begin, DevId = %d, ch = %d, VifMask: 0x%x, IspMask: (%d, %d) ===== \n", __FUNCTION__, nDevId, nSerialCh, DrvIspVifGetInputMask(hIsp), DrvIspGetIspInputMask(hIsp, 0), DrvIspGetIspInputMask(hIsp, 1));

    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
    if (!pChData)
    {
        ISPMID_ERR("%s channel %u already closed\n", __FUNCTION__, nSerialCh);
        CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);
        return -1;
    }

    if (pChData->bChEnabled)
    {
        u32 nChMap;
        unsigned int nVifCh;

        if (((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) || (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)) && !CameraIsp_VifCh2IspPipe(pChData))
        {
            u32 u32ShadowDisableTimeOut = 0;

            if (!(DrvIspVifGetInputMask(hIsp) & 0x1) || (!(DrvIspVifGetInputMask(hIsp) & 0x2) && IspMid_IsHdrType((CameraHDRType_e)pChData->tIspAttr.eHdrType)))
            {
                ISPMID_DBG("------[%s] Warning : VifMask(0x%x) config may NOT correct !!!!!! ------\n", __FUNCTION__, DrvIspVifGetInputMask(hIsp));
                u32ShadowDisableTimeOut = 30;
            }

            if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
            {
                DrvIspSetIspInputMaskRegShadow(hIsp, 0, 0);
                DrvIspSetIspInputMask(hIsp, 0, 1, 1, 0);
            }
            else
            {
                unsigned int uTemp1, uTemp2;

                CameraIspCmdqBuffer_CleanCmdq(pChData, 0);
                CameraIspCmdqBuffer_DeInit(pChData, 0);
                CameraIsp_MaskIspInput(nDevId, eRealTimeModeHDR, 0, 1);
                uTemp2 = DrvIspSetIspInputMask(hIsp, 1, 1, 0, u32ShadowDisableTimeOut);
                uTemp1 = DrvIspSetIspInputMask(hIsp, 0, 1, 0, u32ShadowDisableTimeOut);
                ISPMID_DBG("[IspMask:%d,%d]\n", uTemp1, uTemp2);
            }
        }

        if (pChData->nCtrlFlag & 0x10)
        {
            CameraIsp_TriggerAlgoEvent(pChData->nDevId, nSerialCh, E_ALGO_TYPE_AE, 0);
        }
        if (pChData->nCtrlFlag & 0x20)
        {
            CameraIsp_TriggerAlgoEvent(pChData->nDevId, nSerialCh, E_ALGO_TYPE_AWB, 0);
        }
        if (pChData->nCtrlFlag & 0x40)
        {
            CameraIsp_TriggerAlgoEvent(pChData->nDevId, nSerialCh, E_ALGO_TYPE_AF, 0);
        }

        CameraIsp_EnableChannel3A(nDevId, nSerialCh, 0);
        pChData->bChEnabled = 0;
        nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter(pChData->nDevId);
        _CameraIspUnbindVifWdma2IspDevice(pChData->nIspChWdmaID);

        if ((IspMid_GetCtrlMode(pChData->eRunningMode) != E_CTRL_FRAME) || (nCurChDataOpenedCounter == 0))
        {
            g_tIspMidHandler[nDevId].pCurMhalCmdQ = NULL;
            g_tIspMidHandler[nDevId].nCmdQBufMode = 0;
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_NULL);
        }

        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);
        (void)nVifCh;

        nChMap = DrvIspGetDebugFenceID(hIsp, 7) & ~(1 << nSerialCh);
        DrvIspSetDebugFenceID(hIsp, 7, nChMap);

        if (nCurChDataOpenedCounter == 0)
        {
            CameraIsp_UnRegisterCallbackAPI(pChData);
            CameraIspCmdqBuffer_CleanCmdq(pChData, 0);
            CameraIspCmdqBuffer_DeInit(pChData, 0);
        }
        else if (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI)
        {
            u32 nCh;

            CameraIsp_CleanIspCmdqCtxRingBuf(nDevId, pChData);
            for (nCh = 0; nCh < ISP_MAX_CHANNEL; nCh++)
            {
                if (g_tIspMidHandler[nDevId].pChData[nCh] && g_tIspMidHandler[nDevId].pChData[nCh]->bChEnabled)
                {
                    g_tIspMidHandler[nDevId].nCurSerialCh = nCh;
                    break;
                }
            }
        }

        if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_SINGLE) || ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI) && (nCurChDataOpenedCounter == 0)))
        {
            CameraCmdqReleaseCmdqService(nDevId);
        }

        if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData))
        {
            if (nCurChDataOpenedCounter == 0)
            {
                DrvIspPowerOff(pChData->nDevId, hIsp, IspMid_GetCtrlMode(pChData->eRunningMode));
            }
            else if (CameraIsp_VifCh2IspPipe(pChData) == 2)
            {
                DrvIspPowerOffYuvPipe(hIsp);
            }

            CameraIspSetCus3ABypass(nDevId, nSerialCh, 7, 0);
            if (!(pChData->nCtrlFlag & 0xA))
            {
                goto MhalCameraClose_Exit;
            }
        }

        CameraIsp_WorkQueueFlush(pChData, (IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI) ? 0 : nCurChDataOpenedCounter, 0);
        CameraIsp_WorkQueueDeInit(pChData, nCurChDataOpenedCounter);

        if (nCurChDataOpenedCounter == 0)
        {
            CameraIsp_HdrPipeDeInit(CameraIsp_VifCh2IspPipe(pChData), pChData);
        }

        CameraIsp_EnableIspRegShadow(nDevId, pChData->eRunningMode, 0, 0);

        if (nCurChDataOpenedCounter == 0)
        {
            Camera3DNR_DeInit(pChData);
            CameraIspAlgo_3A_StatisticDeInit(pChData);
            CameraIspAlgo_WDR_DeInit(pChData);
            DrvIspExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 1);
            DrvIspPowerOff(pChData->nDevId, hIsp, IspMid_GetCtrlMode(pChData->eRunningMode));
        }

        CameraIspAlgo_WDR_ReleaseBuffer(pChData);
        CameraIsp_HdrPipeReleaseBuffer(CameraIsp_VifCh2IspPipe(pChData), pChData);
        Camera3DNR_ReleaseBuffer(pChData, 1, 1);
        CameraMload_DeInit(pChData);
        CameraIsp_StatisticsReleaseBuffer(pChData);

        if ((IspMid_GetCtrlMode(pChData->eRunningMode) == E_CTRL_REALTIME_MULTI) && nCurChDataOpenedCounter)
        {
            u32 nAvailChnId;
            IspMidChData_t *pAvailChData;

            g_tIspMidHandler[nDevId].pCurMhalCmdQ = NULL;
            g_tIspMidHandler[nDevId].nCmdQBufMode = 1;
            CameraIspChangeCmdqIfCallBack(nDevId, E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);

            nAvailChnId = g_tIspMidHandler[nDevId].nCurSerialCh;
            pAvailChData = g_tIspMidHandler[nDevId].pChData[nAvailChnId];

            if (g_tIspMidHandler[nDevId].nCmdQBufMode == 1)
            {
                if (CameraIspCmdqBuffer_GetNextWrBufPtr(pAvailChData) == 0)
                {
                    g_tIspMidHandler[nDevId].nCurAfifoId = CameraIsp_GetVifChBySensorId(pAvailChData->nSensorID, pAvailChData->nIspChWdmaID) ? 1 : 0;
                    DrvIspVifVcMux2PipeSelect(hIsp, 0, 1, g_tIspMidHandler[nDevId].nCurAfifoId);
                    CameraContextSwitchIspPipeActive(nAvailChnId, pAvailChData, pAvailChData->nFrameCount);
                    CameraIsp_MaskIspInput(nDevId, pAvailChData->eRunningMode, CameraIsp_VifCh2IspPipe(pAvailChData), 0);
                    CameraIspCmdqBuffer_FinishBufferWrite(pAvailChData);
                    ISPMID_INFO(KERN_WARNING "==[Close][Cnt%d][Ch%d][Afifo%d] Kick 1st frame SUCCESS==\n", nCurChDataOpenedCounter, nAvailChnId, g_tIspMidHandler[nDevId].nCurAfifoId);
                }
                else
                {
                    ISPMID_ERR("[%s][%d][%d] Isp cmdq get next write buffer pointer failed\n", __FUNCTION__, nDevId, nAvailChnId);
                }
            }
        }
    }

MhalCameraClose_Exit:
    CameraIspAlgo_3A_IQ_DeInit(pChData);

    {
        u32 nIqfileIndex = IspMid_IsSensorBindExist(pChData->nSensorID) ? pChData->nSensorID : 0;

        if (pChData->sIspCfgDbgHnd)
        {
            CameraIspAlgo_UnloadIQFile(nIqfileIndex, &pChData->sIspCfgDbgHnd);
        }
        pChData->sIspCfgDbgHnd = NULL;
    }

    g_tIspMidHandler[nDevId].pChData[nSerialCh] = NULL;
    CamOsMemRelease(pChData);

    CamOsMutexUnlock(&g_tIspMidHandler[nDevId].tGlobalLock);

    ISPMID_INFO(KERN_WARNING "===== %s, %d end. ===== \n", __FUNCTION__, 18829);

    return nRet;
}

void _MhalCameraInsideClose(u32 nDevId, u32 nSerialCh)
{
    IspMidChData_t *pChData;
    unsigned int nCurChDataOpenedCounter;

    ISPMID_INFO(KERN_WARNING "\n===== %s begin, DevId = %d, ch = %d, VifMask: 0x%x ===== \n", __FUNCTION__, nDevId, nSerialCh, DrvIspVifGetInputMask(DrvIspGetHandle(nDevId)));

    pChData = g_tIspMidHandler[nDevId].pChData[nSerialCh];
    if (!pChData)
    {
        ISPMID_ERR("%s channel %u already closed\n", __FUNCTION__, nSerialCh);
        return;
    }

    if (pChData->bChEnabled)
    {
        unsigned int nVifCh;

        if (pChData->nCtrlFlag & 0x10)
        {
            CameraIsp_TriggerAlgoEvent(pChData->nDevId, nSerialCh, E_ALGO_TYPE_AE, 0);
        }
        if (pChData->nCtrlFlag & 0x20)
        {
            CameraIsp_TriggerAlgoEvent(pChData->nDevId, nSerialCh, E_ALGO_TYPE_AWB, 0);
        }
        if (pChData->nCtrlFlag & 0x40)
        {
            CameraIsp_TriggerAlgoEvent(pChData->nDevId, nSerialCh, E_ALGO_TYPE_AF, 0);
        }

        CameraIsp_EnableChannel3A(nDevId, nSerialCh, 0);
        pChData->bChEnabled = 0;
        nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter(pChData->nDevId);
        ISPMID_INFO(KERN_WARNING "===== OpenedCounter=%d ===== \n", nCurChDataOpenedCounter);
        _CameraIspUnbindVifWdma2IspDevice(pChData->nIspChWdmaID);

        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID, pChData->nIspChWdmaID);
        (void)nVifCh;

        CameraIsp_WorkQueueFlush(pChData, nCurChDataOpenedCounter, 0);
        CameraIsp_WorkQueueDeInit(pChData, nCurChDataOpenedCounter);

        if (nCurChDataOpenedCounter == 0)
        {
            CameraIsp_HdrPipeDeInit(CameraIsp_VifCh2IspPipe(pChData), pChData);
            Camera3DNR_DeInit(pChData);
            CameraIspAlgo_3A_StatisticDeInit(pChData);
            CameraIspAlgo_WDR_DeInit(pChData);
        }

        CameraIspAlgo_WDR_ReleaseBuffer(pChData);
        CameraIsp_HdrPipeReleaseBuffer(CameraIsp_VifCh2IspPipe(pChData), pChData);
        Camera3DNR_ReleaseBuffer(pChData, 1, 1);
        CameraMload_DeInit(pChData);
        CameraIsp_StatisticsReleaseBuffer(pChData);
    }

    ISPMID_INFO(KERN_WARNING "===== %s, %d end. ===== \n", __FUNCTION__, 19023);
}

int CameraOpen(CameraMode_e eMode)
{
    CameraOpenAttr_t tAttr;

    memset(&tAttr, 0, sizeof(CameraOpenAttr_t));
    tAttr.ePixelFmt = eCameraPixelFormat_Invalid;
    tAttr.eBayerID = eCamerBayerID_Invalid;
    tAttr.eMode = eMode;

    return MhalCameraOpen(0, &tAttr);
}

void CameraClose(void)
{
    MhalCameraClose(0, 0);
}

int CameraInit(u32 nDevId)
{
    int sRet;

    sRet = DrvIspResume(nDevId);

    return sRet;
}

void CameraDeInit(u32 nDevId)
{
    CameraCmdqReleaseCmdqService(nDevId);
    DrvIspSuspend(nDevId);
}
