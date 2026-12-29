#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/hal/mercury6/inc/camalgo/iq_apiset.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../../ispalgo/hal/mercury6/pub/mi_isp_iq_datatype.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../mload/drv/inc/mload_common.h"
#include "../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr2.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr3.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr4.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_3dnr5.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_af1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_alsc.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bnr.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_bpfc.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ci.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_ct_spk.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_decomp.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_dpc.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_gain1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_hdr.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_log.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_lsc.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_mlnr1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_pxl1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_rgbir.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_shp.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_sta.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_wdr1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xnr.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_xvr.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee1.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yee2.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp_yuv.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp0.h"
#include "../../../isp/hal/mercury6/pub/Mercury6_reg_isp1.h"
#include "../../../isp/hal/mercury6/pub/hal_isp_af.h"
#include "../../../isp/common/drv_ms_isp_general.h"
#include "../../../isp/hal/mercury6/pub/hal_isp.h"
#include "../../../isp/hal/mercury6/pub/hal_isp_shadow.h"
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../inc/isp_utility.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/libcamera_private.h"
#include "../../inc/isp_cus3a_sync.h"
#include "../../../vif/hal/mercury6/pub/vif_datatype.h"
#include "mi_isp_api_id.h"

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

static inline void _IspMid_ReadChipInfo(void);
void CameraIspSetCus3ABypass(int mode, int bypass);
inline u32 CameraIspGetCus3ABypass(void);
u64 CameraGetCurTime(CamOsTimeDiffUnit_e eUnit);
u8 CameraIsp_MaskVifInput(CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn);
u8 CameraIsp_MaskIspInput(CameraMode_e eRunningMode, u32 nPipe, u8 u8MaskEn);
u32 CameraIsp_EnableIspRegShadow(CameraMode_e eRunningMode, u32 nPipe, u8 u8En);
void IspMidRegWM(MHAL_CMDQ_CmdqInterface_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uVal, u16 Mask);
u16 IspReadRegWithBankAddr(u32 u32BankAddr);
static inline u8 _IspMid_ReadDramId(void);
static inline u16 _IspMid_ReadResolutionId(void);
static inline MS_BOOL CameraIsp_CheckChipCapability(CameraOpenAttr_t *pAttr);
static inline u16 _IspMid_GetVpeCmdqFenceId(void);
int CameraIsp_RegisterCallbackAPI(IspMidChData_t *pChData);
int CameraIsp_UnRegisterCallbackAPI(IspMidChData_t *pChData);
u8 IspMid_IsFrameMode(CameraMode_e eMode);
u8 IspMid_IsEnableHdrPipe(CameraMode_e eMode);
inline u8 IspMid_IsHdrType(CameraHDRType_e eHdrType);
u8 IspMid_IsRGBIRType(SEN_RGBIR eRGBIRID);
inline u8 IspMid_IsPost3DNR(CameraMode_e eMode, CameraHDRType_e eHdrType);
inline u8 IspMid_IsYUV(CameraPixelFormat_e ePixelFmt, IspMidChData_t *pChData);
inline u8 IspMid_IsGamma16to12Enable(CameraMode_e eMode, CameraHDRType_e eHdrType, CameraPixelFormat_e ePixelFmt);
inline u8 IspMid_IsSensorBindExist(u32 nSensorID);
static inline void CameraSwitchToNextIqIndex(IspMidChData_t *pChData);
static inline void CameraSwitchToNextIqPerFrameIndex(IspMidChData_t *pChData);
static inline void _IspIqApplySimpleBayerShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char nLoadAllMode, HalIspRegShadowPerFrame_t *pShdPerFrame);
static inline void _IspIqApplyShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char nLoadAllMode, HalIspRegShadowPerFrame_t *pShdPerFrame);
static inline void _CameraIsp_ApplyIQ(IspMidHandle_t *pIspMidHandler, u32 nChIndex, CameraIqGroup_e eIqGroup, u32 utIq_index, u32 utIqPerFrame_index);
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
inline int CameraMload_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraMload_DeInit(IspMidChData_t *pChData);
void CameraIsp_3A_FrameCntInit(IspMidChData_t *pChData, u32 nSerialCh);
inline int CameraIspAlgo_GetAeHdrModeBySensorGainShutter(u32 u32ae_gain_ctl_num, u32 u32ae_shutter_ctl_num, MS_U8 eRunningMode, MS_U8 *pu8hdr_mode);
inline int CameraIspAlgo_DoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param);
int CameraIspAlgo_DoHdrLinearAeConversion(u32 nVifCh, CameraMode_e eMode, IspMidChData_t *pChData, SensorShutterInfo_t *ptSensorShutterInfo, u32 nSnrGainMin, u32 nSnrGainMax);
void CameraIspAlgo_3A_IQ_Init(IspMidChData_t *pChData, u32 nSerialCh, SensorShutterInfo_t *pShutterInfo, u32 GainMinInfo, u32 GainMaxInfo, u32 IspGainMax, u16 IQWidth, u16 IQHeight, u16 Rgain, u16 Ggain, u16 Bgain);
inline void CameraIspAlgo_3A_IQ_DeInit(IspMidChData_t *pChData);
inline void CameraIspAlgo_SnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
inline void CameraIspAlgo_RoseSnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
void CameraIspAlgo_IQ_SizeConfig(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_StatisticInit(IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_StatisticDeInit(void);
static inline int CameraIspAlgo_WDR_AllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, u32 nWidth, u32 nHeight);
static int CameraIspAlgo_WDR_ReleaseBuffer(IspMidChData_t *pChData);
static void CameraIspAlgo_WDR_Init(IspMidChData_t *pChData, u32 nWidth, u32 nHeight);
inline void CameraIspAlgo_WDR_DeInit(IspMidChData_t *pChData);
inline void CameraIspAlgo_3A_IQ_Config(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_ConfigBackup(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_ConfigRestore(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_ConfigCheck(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
inline void CameraIspAlgo_3A_IQ_LoadApiBin(u32 nSerialCh);
void CameraIspAlgo_DoAe(ISP_DRV_HANDLE isp_drv_handle, IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_DoAwb(IspMidChData_t *pChData, IspAllStats_t *ptStats);
static inline void CameraISP_SyncIqDirtyShd(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx);
static inline void CameraISP_UpdateIqDirtyShd(IspMidChData_t *pChData);
static inline void CameraISP_UpdateIqShdPerFrame(IspMidChData_t *pChData);
static inline void CameraISP_UpdateIqTableISP(IqInfo_t *pIqDst, IqInfo_t *pIqSrc);
static inline void CameraISP_UpdateIqTableSCL(IqInfo_t *pIqDst, IqInfo_t *pIqSrc);
static inline void CameraISP_UpdateIqTableMload(IqInfo_t *pIqDst, IqInfo_t *pIqSrc);
static inline void CameraISP_UpdateIqTable(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx);
void CameraIspAlgo_DoIq(IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_DoIqPerFrame(IspMidChData_t *pChData, IspAllStats_t *ptStats);
inline void CameraIspAlgo_RefreshIqGainData(IspMidChData_t *pChData);
int CameraTimeDiff(CameraTimeInfo_t *ptStart, CameraTimeInfo_t *ptEnd, CamOsTimeDiffUnit_e eUnit);
void CameraIspAlgo_UpdateIQ(IspMidChData_t *pChData, IspAllStats_t *ptStats, u32 u32FrameNum);
void CameraIsp_SensorShutterGainCompensation(u32 nVifCh, IspMidChData_t *pChData);
void IspMidWqApplyIqShadow(void *pParam);
IspMidWorkResult_e CameraIsp_AddIqShadowWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspShadowFrmCntDiff, CameraIqGroup_e eCameraShadowGroup);
void IspMidWqApplyDGain(void *pParam);
inline IspMidWorkResult_e CameraIsp_AddDGainWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff);
inline void IspMidApplyDGainMode(u16 nDgainMode);
inline void IspMidWqSetSensorShutter(void *pParam);
inline void IspMidWqSetSensorGain(void *pParam);
IspMidWorkResult_e CameraIsp_AddSensorShutterGainWorkQueue(u32 nVifCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Shutter_Frm_Cnt_Diff, u32 u32Gain_Frm_Cnt_Diff);
void IspWqIspApplyAeOutputParam(void *pParam);
inline void CameraISP_AddAeOutputParamWorkQueue(u32 nChSerialNum, IspMidChData_t *pChData, u64 uFrameID, u32 u32IspAeOutputParamFrameDiff);
inline void CameraIsp_SensorAeNotify(u32 nVifCh, IspMidChData_t *pChData, SensorNotifyType_e eNofityFrameType);
void CameraIspAlgo_AWB_SwitchSourceHdrPipe(u32 nSerialCh, IspMidChData_t *pChData);
static inline void CameraIspAlgo_AWB_SwitchSourceHdrPipeFrameMode(u32 nSerialCh, IspMidChData_t *pChData);
static inline void CameraIspAlgo_Histo_SwitchSourceHdrPipeFrameMode(u32 nSerialCh, IspMidChData_t *pChData);
static void SensorFrameDoneProc(void *pData, void *pParam, void *pParam_MappingVifId);
static void SensorFrameDoneISR(void *pData);
inline u64 CameraIspAlgo_AlignNextSensorFID(IspMidChData_t *pChData, u32 u32NextIqFrmCntDiff);
int CameraIspAlgo_IQProcFrame(u32 nCh, IspMidChData_t *pChData, MS_BOOL bCus3AProcFlag, u8 u8Sync3aMode);
void FrameDoneProcFrameMode(IspMidChData_t *pChData, u32 nParam);
u8 IspMid_IsSync3AMode(IspMidChData_t *pChData);
static u8 IspMid_IsBypassSensorSetting(u32 nCh, IspMidChData_t *pChData);
static void CameraIsp_Sync3AInit(u32 nSerialCh, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
static void CameraIsp_Sync3ADeinit(u32 nSerialCh, IspMidChData_t *pChData);
static void CameraIsp_Sync3aRefreshFrameStatsInfo(IspMidChData_t *pChData);
static u8 CameraIsp_Sync3ACollectStats(u32 nCh, IspMidChData_t *pChData, IspAllStats_t *ptStats);
static void CameraIsp_Sync3AApplyResult(u32 nMasterCh, IspMidChData_t *pMaster, MS_BOOL bCus3AProcFlag);
static void CameraIsp_Sync3AProcFrame(IspMidChData_t *pChData);
static inline void FrameDoneProcRealTimeMode(IspMidChData_t *pChData, u32 nSerialCh);
void FrameDoneProc(void *pData, void *pParam);
void FrameStartProc(void *pData, void *pParam);
void CameraIsp_UpdateFPS(IspMidChData_t *pChData);
int CameraContextSwitchIspPipeActive(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo);
int CameraContextSwitchIspPipeBypass(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo);
int CameraContextSwitch(u32 nSerialCh, u64 nMetaInfo);
static s32 CameraMemAlloc(u32 nDevId, u8 *pu8Name, u32 nSize, u64 *pPtr);
static s32 CameraMemFree(u32 nDevId, u64 u64MiuAddr);
static void *CameraMemMap(u64 u64MiuAddr, u32 u32Size, u8 bCache);
static inline void CameraMemUnmap(void *pVirtAddr);
static s32 CameraFlushCache(void *pVirtAddr, u32 u32Size);
int CameraAllocDmaBuffer(u32 nDevId, void *ptMemAlloc, char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pVirtAddr, u32 *pMiuAddr, u8 bCache);
int CameraFreeDmaBuffer(u32 nDevId, u32 nMiuAddr, u32 nVirt, u32 nBufSize);
int CameraIsp_WorkQueueInit(IspMidChData_t *pChData, u32 u32OpenCnt);
int CameraIsp_WorkQueueFlush(IspMidChData_t *pChData, u32 u32OpenCnt, MS_BOOL bReOpenFlag);
int CameraIsp_WorkQueueDeInit(IspMidChData_t *pChData, u32 u32OpenCnt);
int CameraIsp_InitChannelFmt(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_InitIspAttribute(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeAllocateBuffer(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
inline int CameraIsp_HdrPipeReleaseBuffer(u32 nPipe, IspMidChData_t *pChData);
int CameraIsp_HdrPipeInit(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeDeInit(u32 nPipe, IspMidChData_t *pChData);
static int CameraIsp_RawFetchConfig(CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int CameraRawFetch(u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int CameraRawFetchTrigger(u32 nSerialCh, CameraRawFetchNode_e eNode);
static int CameraIsp_RawStoreConfig(CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg);
inline void CameraISP_ImageStoreLineCntHitProc(void *pData, void *pParam);
int CameraRawStore(u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);
int CameraIspAlgo_LoadIQFile(u32 nCh, void **hnd);
inline void CameraIspAlgo_UnloadIQFile(u32 nSensorId, void **hnd);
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
int CameraSetAFFilterSq(int nCh, const void *data);
int CameraGetAFFilterSq(int nCh, void *data);
int CameraSetAFPreFilter(int nCh, const void *data);
int CameraGetAFPreFilter(int nCh, void *data);
int CameraSetAFYMap(int nCh, const void *data);
int CameraGetAFYMap(int nCh, void *data);
int CameraSetAFLdg(int nCh, const void *data);
int CameraGetAFLdg(int nCh, void *data);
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
inline int CameraIsp_GetStatusCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn);
int CameraIsp_SensorI2cRead(unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_SensorI2cWrite(unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_GetFrameMetaDataInfo(u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
inline int CameraIsp_SaveFrameMetaDataInfoToPool(IspMidChData_t *pChData);
int CameraIsp_SetNextFramePTS(CameraSetFramePts_t *ptSetFramePts);
int CameraIspEnableIrq(CameraIrqMode_e eMode, u32 u32Enable);
int CameraIspCheckIrq(CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus);
int CameraIsp_GetIrqNum(u32 *pIrqNum);
int CameraIsp_Suspend(void);
inline int CameraIsp_Resume(void);
int CameraCheckExtWdma420(void);
int CameraIspAssignMetadataBuffer(u32 nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer);
int CameraIspConfigAckTie1(u32 nSerialCh, u8 bEn);
inline void CameraIsp_TriggerFrameEvent(u32 nSerialCh, u32 nType);
inline void CameraIsp_ConfigFrameEvent(u32 nSerialCh, u32 nBypassAlgo);
void CameraIsp_TriggerAlgoEvent(u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);
void CameraIsp_ReopenEvent(u32 nSerialCh);
int CameraISP_ImageGetResolution(u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth);
int CameraISP_ImageStoreGetCounter(u32 u32Channel, u32 *pu32IspImageStoreCounter);
inline void CameraISP_ImageStoreDoneProc(void *pData, void *pParam);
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
static inline void CameraCmdqBufModeRegWM(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
static inline void CameraCmdqBufModeRegW(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
static inline unsigned int CameraCmdqBufModeRegWMaskMulti(struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
int CameraIspAddCmdqWaitEventCmd(MHAL_CMDQ_CmdqInterface_t *pCmdqIF, IspCmdqIrqEvent_e eIrqEvent);
void CameraIspChangeCmdqIfCallBack(IspCmdqIfCbMode_e eIspCmdqIfCbMode);
MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(MHAL_CMDQ_CmdqInterface_t *pNew, u8 bCmdQBufEn);
inline int CameraCmdqGetCmdqService(void);
inline void CameraCmdqReleaseCmdqService(void);
inline int CameraIspCmdqBuffer_IndexMode_Init(void *ptMemAlloc, IspMidChData_t *pChData);
int CameraIspCmdqBuffer_IndexMode_DeInit(IspMidChData_t *pChData);
inline int CameraIspCmdqBuffer_IndexMode_Enable(u32 uSerialCh, IspMidChData_t *pChData, u32 bEn);
static inline u16 CameraIspCmdqBuffer_IndexMode_GetSkipRegBank(unsigned int uRegBank);
int CameraIspCmdqBuffer_IndexMode_RegWM(IspMidChData_t *pChData, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
inline void CameraIspCmdqBuffer_IndexMode_KickoffSlave(MHAL_CMDQ_CmdqInterface_t *pMasterCmdqIF, IspMidChData_t *pChData);
inline void CameraIspCmdqBuffer_IndexMode_WaitSlave(MHAL_CMDQ_CmdqInterface_t *pMasterCmdqIF, IspMidChData_t *pChData);
void CameraIspCmdqBufffer_IndexMode_Dump(u32 uSerialCh);
inline int CameraIspCmdqBuffer_IndexMode_GetService(void);
inline void CameraIspCmdqBuffer_IndexMode_ReleaseService(void);
int CameraIspCmdqBuffer_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
inline int CameraIspCmdqBuffer_DeInit(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_GetNextWrBufPtr(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_FinishBufferWrite(IspMidChData_t *pChData);
inline int CameraIspCmdqBuffer_Process(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_CleanCmdq(void);
void CameraOS_MutexLock(void);
void CameraOS_MutexUnlock(void);
void IspMidEarlyInit(void);
void CameraFinalRelease(void);
int CameraDebugShowInfo(u32 nCh, char *sBuf, u32 nMaxLen);
inline void CameraDebugSetSensorFPS(int nCh, unsigned int nFps);
MLOAD_HANDLE CameraDebugGetMloadHandle(void);
void CameraDebugSetControlFlag(int nCh, u32 nItem, unsigned char bEn);
void CameraDebugAE(int nCh, int cmd, int val);
void CameraDebugAWB(int nCh, int cmd, int val);
void CameraDebugAF(int nCh, int cmd, int val);
void CameraDebugIQ(int nCh, int cmd, int val);
unsigned int CameraIsp_ChDataOpenedCounter(void);
inline unsigned int CameraIsp_GetVifChBySensorId(unsigned int nSensorId);
inline unsigned int CameraIsp_GetMappingVifCh(IspMidChData_t *pChData);
inline unsigned int CameraIsp_GetVifHdrChOffset(void);
inline unsigned int CameraIsp_VifCh2IspPipe(unsigned int nVifCh, IspMidChData_t *pChData);
int CameraIsp_CheckOpenAttrParamValid(CameraOpenAttr_t *pOpenAttr);
inline void CameraIspFPGA_LoadRegister(CameraOpenAttr_t *pOpenAttr);
int MhalCameraOpen(CameraOpenAttr_t *pOpenAttr);
void MhalCameraClose(u32 nSerialCh);
void _MhalCameraInsideClose(u32 nSerialCh);
int CameraOpen(CameraMode_e eMode);
void CameraClose(void);
int CameraInit(void);
void CameraDeInit(void);

IspMidHandle_t g_tIspMidHandler;
u16 g_Ispmid_globallock_Inited;

unsigned int g_nIspSkipFuncFlag;

IspAlgoInputHandle g_IspAlgoInput;

static u16 gu16CmdIspIdleFenceId;
static u32 g_nIspOpenSeq;
static u16 gu16CmdIspDmaFenceId;

MS_S32 g_IspLoaclMhalCmdqAvailableID = -1;

int CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize);

u32 IspGetRiuAddrBase(void);
u32 GetMiuSelBoundry(void);

void IspDriverThreadWqFlush(void);
int IspDriverThreadWqStatusNumWorks(void);

s32 DrvVif_SNRPad2GroupID(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID);
s32 DrvVif_Group2DevID(u8 u8GroupID, u8 *u8DevID);
s32 DrvVif_Dev2GroupID(u8 u8DevID, u8 *u8GroupID);
s32 DrvVif_Dev2ChnID(u8 u8DevID, u8 *u8ChnID);
u64 DrvVif_GetSensorFrmCnt64(u32 nVifChn);
u32 DrvVif_ChnID2DevID(u32 nChnID);
u32 DrvVif_GetDev2SNRPadID(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId);

s32 DrvVif_GetVifChnByPipe(unsigned int u32VifPipe, unsigned int *u32VifChn);

int DrvVif_GetSensorInputFmt(VIF_CHANNEL_e ch);
int DrvVif_GetWdmaInputFmt(int wdma_id);

static ChipInfo_t g_ChipInfo;
static inline void _IspMid_ReadChipInfo(void)
{
    CamOsDramInfo(&g_ChipInfo.tDramInfo);
    g_ChipInfo.u32ChipId = CamOsChipId();
    g_ChipInfo.u32ChipRevision = CamOsChipRevision();
    g_ChipInfo.u16ResolutionId = _IspMid_ReadResolutionId();

    ISPMID_INFO("DRAM Info:  Size %d    Type %d    Bus %d\n", g_ChipInfo.tDramInfo.nBytes, g_ChipInfo.tDramInfo.nType, g_ChipInfo.tDramInfo.nBusWidth);
    ISPMID_INFO("Chip ID: 0x%X    Revision: 0x%X\n", g_ChipInfo.u32ChipId, g_ChipInfo.u32ChipRevision);
    ISPMID_INFO("Resolution ID: 0x%X\n", g_ChipInfo.u16ResolutionId);
}

static u32 g_Cus3ABypassMode;
static u8 g_au8AeSource[32];
void CameraIspSetCus3ABypass(int mode, int bypass)
{
    u32 u32Mode = mode;

    if (bypass)
        g_Cus3ABypassMode |= u32Mode;
    else
        g_Cus3ABypassMode &= ~u32Mode;

    ISPMID_DBG("[%s] mode = 0x%x, bypass = %d\n", __FUNCTION__, mode, bypass);
}

inline u32 CameraIspGetCus3ABypass(void)
{
    return g_Cus3ABypassMode;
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

    u8PreMaskEn = DrvIsp_SetIspInputMask(hIsp, nPipe, u8MaskEn, 1);
    if (!IspMid_IsFrameMode(eRunningMode) && IspMid_IsEnableHdrPipe(eRunningMode))
        DrvIsp_SetIspInputMask(hIsp, nPipe + 1, u8MaskEn, 1);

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

static inline u8 _IspMid_ReadDramId(void)
{
    return DrvIsp_ReadDramId();
}

static inline u16 _IspMid_ReadResolutionId(void)
{
    return DrvIsp_ReadResolutionId();
}

static inline MS_BOOL CameraIsp_CheckChipCapability(CameraOpenAttr_t *pAttr)
{
    return DrvIsp_CheckChipCapability(pAttr->nCropWidth, pAttr->nCropHeight);
}

static inline u16 _IspMid_GetVpeCmdqFenceId(void)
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

    if (DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_FRAME_DONE, FrameDoneProc, &g_tIspMidHandler))
        return -1;

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        if (DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_FRAME_START, FrameStartProc, &g_tIspMidHandler))
            return -1;
    }

    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA0_HIT_LINE_CNT, SensorFrameDoneISR, (void *)0);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA1_HIT_LINE_CNT, SensorFrameDoneISR, (void *)1);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA2_HIT_LINE_CNT, SensorFrameDoneISR, (void *)2);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[3])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[3] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA3_HIT_LINE_CNT, SensorFrameDoneISR, (void *)3);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[4])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[4] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA4_HIT_LINE_CNT, SensorFrameDoneISR, (void *)4);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[5])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[5] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA5_HIT_LINE_CNT, SensorFrameDoneISR, (void *)5);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[6])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[6] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA6_HIT_LINE_CNT, SensorFrameDoneISR, (void *)6);
    if (!g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[7])
        g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[7] = ISRCB_RegisterCallback(eISRCB_ID_ISP_WDMA7_HIT_LINE_CNT, SensorFrameDoneISR, (void *)7);

    return 0;
}

int CameraIsp_UnRegisterCallbackAPI(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pChData || !hIsp)
    {
        ISPMID_DBG("%s channel not exist\n", __FUNCTION__);
        return -1;
    }

    DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_FRAME_START, NULL, NULL);
    DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_FRAME_DONE, NULL, NULL);
    DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, NULL, NULL);

    if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0])
        ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0]);
    g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[0] = NULL;
    if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1])
        ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1]);
    g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[1] = NULL;
    if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2])
        ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2]);
    g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[2] = NULL;
    if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[3])
        ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[3]);
    g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[3] = NULL;
    if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[4])
        ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[4]);
    g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[4] = NULL;
    if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[5])
        ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[5]);
    g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[5] = NULL;
    if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[6])
        ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[6]);
    g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[6] = NULL;
    if (g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[7])
        ISRCB_UnRegisterCallback(g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[7]);
    g_tIspMidHandler.hIsrCB_SnrFrameDone_Hnd[7] = NULL;

    return 0;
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

inline u8 IspMid_IsHdrType(CameraHDRType_e eHdrType)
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

inline u8 IspMid_IsPost3DNR(CameraMode_e eMode, CameraHDRType_e eHdrType)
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

inline u8 IspMid_IsYUV(CameraPixelFormat_e ePixelFmt, IspMidChData_t *pChData)
{
    u8 nRet = 0;

    if ((ePixelFmt == eCameraPixelFormat_YUYV) || (ePixelFmt == eCameraPixelFormat_NV12))
        nRet = 1;
    else if (pChData && (pChData->tIspAttr.bIsDomainYUV || (pChData->eRunningMode == eFrameModeYUV)))
        nRet = 1;

    return nRet;
}

inline u8 IspMid_IsGamma16to12Enable(CameraMode_e eMode, CameraHDRType_e eHdrType, CameraPixelFormat_e ePixelFmt)
{
    u8 nRet = 0;

    if (IspMid_IsEnableHdrPipe(eMode) || IspMid_IsHdrType(eHdrType) || (ePixelFmt == eCameraPixelFormat_Bayer16BPP))
        nRet = 1;

    return nRet;
}

inline u8 IspMid_IsSensorBindExist(u32 nSensorID)
{
    u8 nRet = 0;

    if (nSensorID >= 4)
        return nRet;

    if (DrvSensorExist(nSensorID) == 0)
        nRet = 1;

    return nRet;
}

static inline void CameraSwitchToNextIqIndex(IspMidChData_t *pChData)
{
    if (!pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch data:%p\n", __FUNCTION__, pChData);
    }

    pChData->ntIq_active_index = (pChData->ntIq_active_index + 1) % 3;
}

static inline void CameraSwitchToNextIqPerFrameIndex(IspMidChData_t *pChData)
{
    if (!pChData->bChEnabled)
    {
        ISPMID_ERR("%s, ch data:%p\n", __FUNCTION__, pChData);
    }

    pChData->ntIqPerFrame_active_index = (pChData->ntIqPerFrame_active_index + 1) % 9;
}

static inline void _IspIqApplySimpleBayerShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char nLoadAllMode, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    unsigned int nIqBlk;
    unsigned int tIqBlk_Group0FE_Table[] = {SHAD_WDRTBL};
    unsigned int nGroup0FE_TableSize = sizeof(tIqBlk_Group0FE_Table) / sizeof(tIqBlk_Group0FE_Table[0]);
    unsigned int nGroup0FE_TableIndex;

    ISPMID_LOG(ISP_LOG_SHADOW, "IspSimpleBayerShadow apply\n");

    if ((eIqGroup == eCameraIqGroup0_FS) || (eIqGroup == eCameraIqGroup0_FE))
    {
        for (nIqBlk = 0; nIqBlk < SHAD_ISP_BLKMAX; nIqBlk++)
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

                DrvIsp_ApplySimpleBayerShadow(handle, &pIspShd->Shd, pShdPerFrame, nIqBlk);
                pIspShd->dirty[nIqBlk] = 0;

                ISPMID_LOG(ISP_LOG_SHADOW, "IspRegSimpleBayer apply ID=%d\n", nIqBlk);
            }
        }
    }
}

static inline void _IspIqApplyShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char nLoadAllMode, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    unsigned int nIqBlk;
    unsigned int tIqBlk_Group0FE_Table[] = {SHAD_WDRTBL};
    unsigned int nGroup0FE_TableSize = sizeof(tIqBlk_Group0FE_Table) / sizeof(tIqBlk_Group0FE_Table[0]);
    unsigned int nGroup0FE_TableIndex;

    ISPMID_LOG(ISP_LOG_SHADOW, "IspShadow apply\n");

    if ((eIqGroup == eCameraIqGroup0_FS) || (eIqGroup == eCameraIqGroup0_FE))
    {
        for (nIqBlk = 0; nIqBlk < SHAD_ISP_BLKMAX; nIqBlk++)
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

                DrvIsp_ApplyShadow(handle, &pIspShd->Shd, pShdPerFrame, nIqBlk);
                pIspShd->dirty[nIqBlk] = 0;

                ISPMID_LOG(ISP_LOG_SHADOW, "IspReg apply ID=%d\n", nIqBlk);
            }
        }
    }
}

static inline void _CameraIsp_ApplyIQ(IspMidHandle_t *pIspMidHandler, u32 nChIndex, CameraIqGroup_e eIqGroup, u32 utIq_index, u32 utIqPerFrame_index)
{
    IspMidChData_t *pChData = pIspMidHandler->pChData[nChIndex];
    MloadCmdqIf_t *pCmdqIF;
    IqInfo_t *pIq;
    ISP_DRV_HANDLE hIsp;
    unsigned char nLoadAllMode;

    pIq = &pChData->tIq[utIq_index];
    hIsp = DrvIsp_GetHandle();

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error! nCh %d\n", __FUNCTION__, 1034, nChIndex);
        return;
    }

    if (!hIsp)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 1041);
        return;
    }

    nLoadAllMode = (IspMid_IsFrameMode(pChData->eRunningMode) == 1) ? 1 : 0;

    if (pChData->tIspAttr.nIspSimpleBayerMode)
        nLoadAllMode |= 0x2;

    switch (eIqGroup)
    {
    case eCameraIqGroup0_FS:
        pChData->nApplyIQFsResult = 0;
        pChData->u32ApplyIQFsCnt++;

        if ((pChData->nCtrlFlag & 0x3) && (pChData->IqNE0.dummy2 != 0xDB))
        {
            if (!pChData->uIspCmdqIndexModeEn || !(pChData->uIspCmdqIdxDirectFrameCounter++ & 0x1))
            {
                if (pChData->tIspAttr.nIspSimpleBayerMode)
                {
                    if (pIspMidHandler->nIspApplySimpleBayerMechanism)
                        _IspIqApplyShadow(hIsp, &pIq->tIqOutput.tIsp, eIqGroup, nLoadAllMode, &pChData->tIqShdPerFrame[utIqPerFrame_index]);
                    else
                        _IspIqApplySimpleBayerShadow(hIsp, &pIq->tIqOutput.tIsp, eIqGroup, nLoadAllMode, &pChData->tIqShdPerFrame[utIqPerFrame_index]);
                }
                else
                {
                    _IspIqApplyShadow(hIsp, &pIq->tIqOutput.tIsp, eIqGroup, nLoadAllMode, &pChData->tIqShdPerFrame[utIqPerFrame_index]);
                }
            }
        }

        if ((pChData->nCtrlFlag & 0xC) && (pChData->IqNE0.dummy2 != 0xDB))
        {
            if (pChData->tIspWdrBuf.nVirt)
            {
                void *pTempWdrBuf = IspMLoadConvertBuffAddr(M6_MLOAD_ID_WDR_LPF, &pIq->tIqOutput.tMload);

                if (pTempWdrBuf)
                    memcpy(pTempWdrBuf, (void *)pChData->tIspWdrBuf.nVirt, IspMLoadGetWdrSize());
                pIspMidHandler->tMemAlloc.flush_cache((void *)pChData->tIspWdrBuf.nVirt, IspMLoadGetWdrSize());
            }

            {
                int bMloadResult;

                pCmdqIF = &pIspMidHandler->tIspCmdQ;

                if (!pIspMidHandler->tIspCmdQ.RegWM)
                    pCmdqIF = NULL;

                bMloadResult = IspMloadCombieSet(pChData->hMload, &pIq->tIqOutput.tMload, pCmdqIF,
                                                 (nLoadAllMode & 0x1) ? (MLOAD_ID_ACT_FORCE | MLOAD_ID_ACT_FRAME_ACTIVE) : MLOAD_ID_ACT_FRAME_ACTIVE);

                pChData->nMloadFireResult = bMloadResult;
                if (bMloadResult == 0)
                {
                    pChData->u32MloadProcCnt++;
                }
                else if (nLoadAllMode & 0x1)
                {
                    pChData->u32MloadLostCnt++;
                }
            }
        }
        else
        {
            pChData->nMloadFireResult = -1;
        }

        if (g_nIspSkipFuncFlag & 0x100)
            DrvIsp_3DNR_PV_Enable(hIsp);
        break;
    case eCameraIqGroup0_FE:
        pChData->nApplyIQFeResult = 0;
        pChData->u32ApplyIQFeCnt++;

        if ((pChData->nCtrlFlag & 0x3) && (pChData->IqNE0.dummy2 != 0xDB))
            _IspIqApplyShadow(hIsp, &pIq->tIqOutput.tIsp, eIqGroup, nLoadAllMode, &pChData->tIqShdPerFrame[utIqPerFrame_index]);
        break;
    default:
        break;
    }
}

void Camera3DNR_GetConfigByLevel(u32 n3DnrLevel, u32 *pnDnrEngineToEnableNum, Isp3DNRCompressLevel_e *ptDnrEngineBitDepth)
{
    switch (n3DnrLevel)
    {
    case 0:
    default:
        *pnDnrEngineToEnableNum = 0;
        ptDnrEngineBitDepth[0] = eIsp3DNRCompressLevel_0;
        ptDnrEngineBitDepth[1] = eIsp3DNRCompressLevel_0;
        break;
    case 1:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineBitDepth[0] = eIsp3DNRCompressLevel_2;
        ptDnrEngineBitDepth[1] = eIsp3DNRCompressLevel_0;
        break;
    case 2:
        *pnDnrEngineToEnableNum = 1;
        ptDnrEngineBitDepth[0] = eIsp3DNRCompressLevel_0;
        ptDnrEngineBitDepth[1] = eIsp3DNRCompressLevel_0;
        break;
    }

    if (*pnDnrEngineToEnableNum > 1)
        *pnDnrEngineToEnableNum = 1;
}

static void Camera3DNR_SoftwareResetFor1stFrame(u32 u323dnr_level)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u32 dnr_engine;
    u32 dnr_engine_en_num = 1;
    Isp3DNRCompressLevel_e tDnrBitDepth[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};

    Camera3DNR_GetConfigByLevel(u323dnr_level, &dnr_engine_en_num, tDnrBitDepth);

    for (dnr_engine = 0; dnr_engine < 1; dnr_engine++)
    {
        if (dnr_engine < dnr_engine_en_num)
            DrvIsp_DNREngineSoftwareResetFor1stFrame(hIsp, dnr_engine, 1);
        else
            DrvIsp_DNREngineSoftwareResetFor1stFrame(hIsp, dnr_engine, 0);
    }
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
    u32 u32DnrEngineIndex;
    u32 u32DnrEngineToEnableNum = 0;
    Isp3DNRCompressLevel_e tDnrBitDepth[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};
    u32 nPhysAddr = 0;
    u32 nVirtAddr = 0;
    u32 nMiuAddr = 0;
    u32 nReqSize;
    u32 nWidth, nHeight;
    u8 u8DramID;

    if (!ptDnrAttr || !ptIspAttr)
        return -1;

    Camera3DNR_GetConfigByLevel(n3DnrLevel, &u32DnrEngineToEnableNum, tDnrBitDepth);

    u8DramID = _IspMid_ReadDramId();

    if (IspMid_IsPost3DNR(ptIspAttr->eMode, ptIspAttr->eHdrType))
    {
        nWidth = ptIspAttr->tCrop.w;
        nHeight = ptIspAttr->tCrop.h;
    }
    else
    {
        nWidth = ptIspAttr->u16InWidth;
        nHeight = ptIspAttr->u16InHeight;
    }

    ptDnrAttr->u16InWidth = nWidth;
    ptDnrAttr->u16InHeight = nHeight;
    ptDnrAttr->eBayerId = ptIspAttr->eSnrBayerID;
    ptDnrAttr->eBitDepth = tDnrBitDepth[0];
    ptDnrAttr->eRowMode = eIspDNRDramRow_2K;

    ptDnrAttr->eBlockWidth = Camera3DNR_BlockWidth(u8DramID, ptDnrAttr->eRowMode, ptDnrAttr->eBitDepth, ptDnrAttr->u16InWidth);

    ptDnrAttr->ePreHistDS = E_ISP_DNR_PREHIST_DS_1_8;

    if (u8DramID == 0)
    {
        ptDnrAttr->u8RefRdmaReqThrd = 0x20;
        ptDnrAttr->u8RefRdmaReqMax = 0x20;
        ptDnrAttr->u8RefWdmaReqThrd = 0x20;
        ptDnrAttr->u8RefWdmaReqMax = 0x20;
    }
    else
    {
        ptDnrAttr->u8RefRdmaReqThrd = 0x40;
        ptDnrAttr->u8RefRdmaReqMax = 0x40;
        ptDnrAttr->u8RefWdmaReqThrd = 0x40;
        ptDnrAttr->u8RefWdmaReqMax = 0x40;
    }

    if (DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType))
    {
        ptDnrAttr->eDataMode = eIspDNRBlockMode;

        if (IspMid_IsFrameMode(pChData->eRunningMode) == 1)
            ptDnrAttr->bRingMode = 0;
        else
            ptDnrAttr->bRingMode = 1;
    }
    else
    {
        ptDnrAttr->eDataMode = (g_ChipInfo.u32ChipRevision == 1) ? eIspDNRBlockMode : eIspDNRLinearMode;
        ptDnrAttr->bRingMode = 0;
    }

    for (u32DnrEngineIndex = 0; u32DnrEngineIndex < u32DnrEngineToEnableNum; u32DnrEngineIndex++)
    {
        if (!pChData->t3dnr_hist_buf[u32DnrEngineIndex].nMiuAddr)
        {
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nWidth = ptDnrAttr->u16InWidth;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nHeight = ptDnrAttr->u16InHeight;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nPitch = ptDnrAttr->u16InWidth;

            nReqSize = DrvIsp_3DNR_CalHistBufSize(ptDnrAttr);

            if (CameraAllocDmaBuffer(pChData->nDevId, ptMemAlloc, "DNR_INFO1", nReqSize, &nPhysAddr, &nVirtAddr, &nMiuAddr, 0) == -1)
            {
                ISPMID_ERR("[%s] Fail to allocate HIST buffer!!!!!\n", __FUNCTION__);
                return -1;
            }

            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nPhysAddr = nPhysAddr;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nVirt = nVirtAddr;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nMiuAddr = nMiuAddr;
            pChData->t3dnr_hist_buf[u32DnrEngineIndex].nBufSize = nReqSize;

            if (pChData->bChEnabled)
                memset((void *)nVirtAddr, 0, nReqSize);

            ptDnrAttr->u32HistBaseAddr = nMiuAddr;
        }

        if (!pChData->t3dnr_ref_buf[u32DnrEngineIndex].nMiuAddr)
        {
            u16 u16AllocBufNum;

            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nWidth = ptDnrAttr->u16InWidth;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nHeight = ptDnrAttr->u16InHeight;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nPitch = ptDnrAttr->u16InWidth;

            u16AllocBufNum = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType) ? 2 : 1;

            nReqSize = DrvIsp_3DNR_CalRefBufSize(ptDnrAttr);

            if (!nReqSize)
                return -1;

            if (CameraAllocDmaBuffer(pChData->nDevId, ptMemAlloc, "DNR_INFO0", nReqSize * u16AllocBufNum, &nPhysAddr, &nVirtAddr, &nMiuAddr, 0) == -1)
            {
                ISPMID_ERR("[%s] Fail to allocate REF buffer!!!!!\n", __FUNCTION__);
                return -1;
            }

            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nPhysAddr = nPhysAddr;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nVirt = nVirtAddr;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nMiuAddr = nMiuAddr;
            pChData->t3dnr_ref_buf[u32DnrEngineIndex].nBufSize = nReqSize * u16AllocBufNum;

            if (pChData->bChEnabled)
                memset((void *)nVirtAddr, 0, nReqSize * u16AllocBufNum);

            if (DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType))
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

        if (DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType) && !pChData->t3dnr_motion_buf[u32DnrEngineIndex].nMiuAddr)
        {
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nWidth = ptDnrAttr->u16InWidth;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nHeight = ptDnrAttr->u16InHeight;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nPitch = ptDnrAttr->u16InWidth;

            nReqSize = DrvIsp_MotionCalBufSize(ptDnrAttr->u16InWidth, ptDnrAttr->u16InHeight);

            if (CameraAllocDmaBuffer(pChData->nDevId, ptMemAlloc, "DNR_INFO2", nReqSize * 2, &nPhysAddr, &nVirtAddr, &nMiuAddr, 0) == -1)
            {
                ISPMID_ERR("[%s] Fail to allocate MOT buffer!!!!!\n", __FUNCTION__);
                return -1;
            }

            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nPhysAddr = nPhysAddr;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nVirt = nVirtAddr;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nMiuAddr = nMiuAddr;
            pChData->t3dnr_motion_buf[u32DnrEngineIndex].nBufSize = nReqSize * 2;

            if (pChData->bChEnabled)
                memset((void *)nVirtAddr, 0, nReqSize * 2);

            if (!ptDnrAttr->bRingMode)
            {
                pChData->stMotionAttr.u32MotBaseRdmaAddr[0] = nMiuAddr;
                pChData->stMotionAttr.u32MotBaseWdmaAddr[0] = nMiuAddr + nReqSize;
            }
            else
            {
                pChData->stMotionAttr.u32MotBaseRdmaAddr[0] = nMiuAddr;
                pChData->stMotionAttr.u32MotBaseWdmaAddr[0] = nMiuAddr;
                pChData->stMotionAttr.u32MotBaseRdmaAddr[1] = nMiuAddr + nReqSize;
                pChData->stMotionAttr.u32MotBaseWdmaAddr[1] = nMiuAddr + nReqSize;

                pChData->stMotionAttr.u32MotBaseRdmaAddr[2] = nMiuAddr;
                pChData->stMotionAttr.u32MotBaseWdmaAddr[2] = nMiuAddr;
                pChData->stMotionAttr.u32MotBaseRdmaAddr[3] = nMiuAddr + nReqSize;
                pChData->stMotionAttr.u32MotBaseWdmaAddr[3] = nMiuAddr + nReqSize;
            }

            ISPMID_INFO("Motion PhyL:0x%x, Virt:0x%x, MIU:0x%x\n", nPhysAddr, nVirtAddr, nMiuAddr);
        }
    }

    return 0;
}

int Camera3DNR_ReleaseBuffer(IspMidChData_t *pChData)
{
    u8 i;

    CamOsPrintf("\n[%s]WdmaId=%d, SensorId=%d, 3DNR_Lvl=%d", __FUNCTION__, pChData->nIspChWdmaID, pChData->nSensorID, pChData->n3DnrLevel);

    for (i = 0; i < 1; i++)
    {
        if (pChData->t3dnr_hist_buf[i].nMiuAddr)
        {
            CamOsPrintf("\n[H] Miu=0x%x", pChData->t3dnr_hist_buf[i].nMiuAddr);
            CameraFreeDmaBuffer(pChData->nDevId, pChData->t3dnr_hist_buf[i].nMiuAddr, pChData->t3dnr_hist_buf[i].nVirt, pChData->t3dnr_hist_buf[i].nBufSize);
            memset(&pChData->t3dnr_hist_buf[i], 0, sizeof(FrameBufferInfo_t));
            pChData->stDnrAttr.u32HistBaseAddr = 0;
        }

        if (pChData->t3dnr_ref_buf[i].nMiuAddr)
        {
            CamOsPrintf("\n[R] Miu=0x%x", pChData->t3dnr_ref_buf[i].nMiuAddr);
            CameraFreeDmaBuffer(pChData->nDevId, pChData->t3dnr_ref_buf[i].nMiuAddr, pChData->t3dnr_ref_buf[i].nVirt, pChData->t3dnr_ref_buf[i].nBufSize);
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
            CamOsPrintf("\n[M] Miu=0x%x", pChData->t3dnr_motion_buf[i].nMiuAddr);
            CameraFreeDmaBuffer(pChData->nDevId, pChData->t3dnr_motion_buf[i].nMiuAddr, pChData->t3dnr_motion_buf[i].nVirt, pChData->t3dnr_motion_buf[i].nBufSize);
            memset(&pChData->t3dnr_motion_buf[i], 0, sizeof(FrameBufferInfo_t));
        }
    }

    return 0;
}

void Camera3DNR_Init(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, u32 n3DnrLevel)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u32 u32DnrEngineIndex;
    u32 u32DnrEngineToEnableNum = 0;
    Isp3DNRCompressLevel_e tDnrBitDepth[2] = {eIsp3DNRCompressLevel_0, eIsp3DNRCompressLevel_0};
    IspROTAttr_t stRotAttr;
    u32 nWidth, nHeight;
    IspMotionAttr_t stMottionAttr;

    memset(&stRotAttr, 0, sizeof(IspROTAttr_t));
    memset(&stMottionAttr, 0, sizeof(IspMotionAttr_t));

    Camera3DNR_GetConfigByLevel(n3DnrLevel, &u32DnrEngineToEnableNum, tDnrBitDepth);

    if ((n3DnrLevel && (ptDnrAttr->eBitDepth != tDnrBitDepth[0])) || (DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType) && (ptDnrAttr->eDataMode != eIspDNRBlockMode)))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 1615);
        return;
    }

    if (IspMid_IsPost3DNR(ptIspAttr->eMode, ptIspAttr->eHdrType))
    {
        nWidth = ptIspAttr->tCrop.w;
        nHeight = ptIspAttr->tCrop.h;
    }
    else
    {
        nWidth = ptIspAttr->u16InWidth;
        nHeight = ptIspAttr->u16InHeight;
    }

    for (u32DnrEngineIndex = 0; u32DnrEngineIndex < u32DnrEngineToEnableNum; u32DnrEngineIndex++)
    {
        if (!pChData->t3dnr_hist_buf[u32DnrEngineIndex].nPhysAddr || !pChData->t3dnr_ref_buf[u32DnrEngineIndex].nPhysAddr || (pChData->t3dnr_hist_buf[u32DnrEngineIndex].nWidth < nWidth)
            || (pChData->t3dnr_hist_buf[u32DnrEngineIndex].nHeight < nHeight) || (pChData->t3dnr_ref_buf[u32DnrEngineIndex].nWidth < nWidth)
            || (pChData->t3dnr_ref_buf[u32DnrEngineIndex].nHeight < nHeight))
        {
            ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 1646);
            continue;
        }

        DrvIsp_DNREngineInit(hIsp, u32DnrEngineIndex, ptDnrAttr);
    }

    stRotAttr.u8MiuReqNum = DrvIsp_ROT_GetMiuReqNum();
    stRotAttr.eRotType = ptIspAttr->eIspRotType;
    stRotAttr.u16InWidth = ptDnrAttr->u16InWidth;
    stRotAttr.u16InHeight = ptDnrAttr->u16InHeight;
    stRotAttr.eBitDepth = (ptDnrAttr->eBitDepth == eIsp3DNRCompressLevel_0) ? eIspDNRBitDepth_12 : eIspDNRBitDepth_8;
    stRotAttr.eDataMode = ptDnrAttr->eDataMode;
    stRotAttr.eRowMode = ptDnrAttr->eRowMode;
    stRotAttr.eBlockWidth = ptDnrAttr->eBlockWidth;
    stRotAttr.u8MiuReqCycle = 0x40;
    stRotAttr.bRingMode = ptDnrAttr->bRingMode;

    if (DrvIsp_RotEngineIsEnable(stRotAttr.eRotType))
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

    DrvIsp_ROTEngineInit(hIsp, &stRotAttr);

    if (DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType) && !ptDnrAttr->bRingMode)
    {
        u32 u32SwapAddr = ptDnrAttr->u32RefBaseWdmaAddr[0];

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
        stMottionAttr.u8RdmaMiuReqNum = DrvIsp_MotionRdmaGetMiuReqNum();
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
        DrvIsp_MotionEngineInit(hIsp, &stMottionAttr);

        if (DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType) && !stMottionAttr.bRingMode)
        {
            u32 u32SwapAddr = pChData->stMotionAttr.u32MotBaseWdmaAddr[0];

            pChData->stMotionAttr.u32MotBaseWdmaAddr[0] = pChData->stMotionAttr.u32MotBaseRdmaAddr[0];
            pChData->stMotionAttr.u32MotBaseRdmaAddr[0] = u32SwapAddr;
        }
    }

    if (pChData->tIspAttr.nIspSimpleBayerMode)
        DrvIsp_NE_EngineInit(hIsp, &stRotAttr, &stMottionAttr);
    else
        DrvIsp_NE_EngineDeInit(hIsp);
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
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pOpenAttr || !pChData)
        return -1;

    if (!pChData->tHwStatisticsBufPoolInfo.nMiuAddr && !pChData->hHwStatisticsBufPoolHandler)
    {
        u32 nPhysAddr = 0;
        u32 nVirtAddr = 0;
        u32 nMiuAddr = 0;
        u16 u16StatisticsBuffNum;
        u32 nReqSize;
        u8 u8CacheEn = 0;
        u32 u32HwBufSizeAligned;

        if (pOpenAttr->ptMemAlloc)
            u8CacheEn = 1;

        memset(&pChData->tRefStatisticsBuf, 0, sizeof(IspAllStats_t));

        u32HwBufSizeAligned = ((DrvIsp_HWBufferAllocSize() + 15) / 16) * 16;

        if (IspMid_IsFrameMode(pOpenAttr->eMode))
        {
            u16StatisticsBuffNum = 8;
            nReqSize = u32HwBufSizeAligned * u16StatisticsBuffNum;
        }
        else
        {
            u16StatisticsBuffNum = 2;
            nReqSize = u32HwBufSizeAligned * u16StatisticsBuffNum;
        }

        if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, "ISP_STATIS", nReqSize, &nPhysAddr, &nVirtAddr, &nMiuAddr, u8CacheEn) == 0)
        {
            if (nVirtAddr)
            {
                memset((void *)nVirtAddr, 0, nReqSize);
            }
            else
            {
                ISPMID_ERR("[%s] Virt ERROR after CameraAllocDmaBuffer, Virt=0x%x, Miu=0x%x, Phys=0x%x", __FUNCTION__, nVirtAddr, nMiuAddr, nPhysAddr);
            }

            DrvIsp_StatisticsMloadMiuSel(hIsp, (nMiuAddr >= GetMiuSelBoundry()) ? 1 : 0);

            pChData->tHwStatisticsBufPoolInfo.nVirt = nVirtAddr;
            pChData->tHwStatisticsBufPoolInfo.nPhysAddr = nPhysAddr;
            pChData->tHwStatisticsBufPoolInfo.nMiuAddr = nMiuAddr;
            pChData->tHwStatisticsBufPoolInfo.nBufSize = nReqSize;
            pChData->tHwStatisticsBufPoolInfo.nWidth = 0;
            pChData->tHwStatisticsBufPoolInfo.nHeight = 0;
            pChData->tHwStatisticsBufPoolInfo.nPitch = 0;

            pChData->hHwStatisticsBufPoolHandler = BufPoolInit(u16StatisticsBuffNum, u32HwBufSizeAligned, nPhysAddr, nVirtAddr, nMiuAddr);

            if (!pChData->hHwStatisticsBufPoolHandler)
            {
                CamOsPanic("CameraIsp_StatisticsAllocateBuffer Fail by BufPoolInit is NULL; BUG_ON(1)");
                return -1;
            }

            if (!IspMid_IsFrameMode(pOpenAttr->eMode))
            {
                BufHandle hStatsBuf = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);

                DrvIsp_HWBufferAssign(hIsp, BufGetMiuAddr(hStatsBuf), BufGetVirtAddr(hStatsBuf), BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler), u8CacheEn);

                pChData->hRefStatisticsBufHandler = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);
                DrvIsp_BufferPtrAssign(hIsp, BufGetVirtAddr(pChData->hRefStatisticsBufHandler), &pChData->tRefStatisticsBuf);
            }
        }
        else
        {
            memset(&pChData->tHwStatisticsBufPoolInfo, 0, sizeof(FrameBufferInfo_t));
            CamOsPanic("CameraIsp_StatisticsAllocateBuffer Fail by ISP_STAT is NULL; BUG_ON(1)");
            return -1;
        }

        return 0;
    }

    return -1;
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
        CameraFreeDmaBuffer(pChData->nDevId, pChData->tHwStatisticsBufPoolInfo.nMiuAddr, pChData->tHwStatisticsBufPoolInfo.nVirt, pChData->tHwStatisticsBufPoolInfo.nBufSize);
        memset(&pChData->tHwStatisticsBufPoolInfo, 0, sizeof(FrameBufferInfo_t));
    }

    return 0;
}

inline int CameraMload_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    if (!pOpenAttr || !pChData)
        return -1;

    IspMLoadSetMemAllocator((MloadMemAllocator_t *)pOpenAttr->ptMemAlloc);
    pChData->hMload = IspMLoadInit(pChData->nDevId);

    if (!pChData->hMload)
    {
        ISPMID_ERR("Mload IspMLoadInit FAIL.\n");
        return -1;
    }

    if (!IspMid_IsFrameMode(pOpenAttr->eMode))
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
    pChData->tIsp_3A_FrameCnt.nIsp3AFrameCountDoAwbPerFrames = 5;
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
        ISPMID_DBG("%s, line:%d error!\n", __FUNCTION__, 2147);
        return -1;
    }

    if (nVifCh > 16)
    {
        ISPMID_DBG("%s, line:%d error!\n", __FUNCTION__, 2153);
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

void CameraIspAlgo_3A_IQ_Init(IspMidChData_t *pChData, u32 nSerialCh, SensorShutterInfo_t *pShutterInfo, u32 GainMinInfo, u32 GainMaxInfo, u32 IspGainMax, u16 IQWidth, u16 IQHeight, u16 Rgain, u16 Ggain, u16 Bgain)
{
    AeInitParam_t tAeInit;
    AeInput_t *pAeInput = &g_IspAlgoInput.ae;
    SensorShutterInfo_t ShutterHdrLongInfo;
    u32 GainHdrLongMinInfo, GainHdrLongMaxInfo;
    unsigned int nVifCh;
    AwbInput_t *pAwbInput = &g_IspAlgoInput.awb;
    IqInput_t *pIqInput = &g_IspAlgoInput.iq;
    IQDEBUG_t tTempInitIqDbg =
    {
        1,
        0,
        0,
        0,
        0,
        16,
        0,
        0,
        16,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        10,
        45,
        63,
        71,
        150,
        200,
        0,
        0,
    };

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    tAeInit.FNx10 = 18;
    tAeInit.Size = sizeof(AeInitParam_t);
    tAeInit.fps = 30;
    tAeInit.isp_gain = 1024;
    tAeInit.isp_gain_max = IspGainMax;
    tAeInit.sensor_gain = 1024;
    tAeInit.sensor_id[0] = 0;
    tAeInit.shutter = 300;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        if (DrvSensorGetShutterInfo(nVifCh + CameraIsp_GetVifHdrChOffset(), &ShutterHdrLongInfo))
            return;
        if (DrvSensorGetAEMinMaxGain(nVifCh + CameraIsp_GetVifHdrChOffset(), &GainHdrLongMinInfo, &GainHdrLongMaxInfo))
            return;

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

    pChData->tAe.tAeDbg.AE_DEBUG_ENABLE_AE = 1;
    pChData->tAe.tAeDbg.AE_DEBUG_LEVEL = 0;
    pAeInput->tAEDebug = &pChData->tAe.tAeDbg;

    pAeInput->AvgBlkX = pChData->tIspAttr.tAeWin.u2BlkNum_x;
    pAeInput->AvgBlkY = pChData->tIspAttr.tAeWin.u2BlkNum_y;

    pChData->tAe.tAeOutput.FNx10 = 18;
    pChData->tAe.tAeOutput.CurYx10 = 100;
    pChData->tAe.tAeOutput.Shutter = 300;
    pChData->tAe.tAeOutput.SensorGain = 1024;
    pChData->tAe.tAeOutput.IspGain = 1024;
    pChData->tAe.tAeOutput.ShutterHDR = 30;
    pChData->tAe.tAeOutput.SensorGainHDR = 1024;
    pChData->tAe.tAeOutput.IspGainHDR = 1024;
    pChData->tAe.tAeOutput.IRGain = 1024;

    pChData->tAe.hAe = AeInit(pChData->sIspCfgDbgHnd, &tAeInit, pAeInput, &pChData->tAe.tAeOutput);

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

    pChData->tAwb.hAwb = AwbInit(pChData->sIspCfgDbgHnd, pAwbInput, &pChData->tAwb.tAwbOutput);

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

    if (pChData->tIspAttr.nIspSimpleBayerMode)
    {
        pIqInput->nMode = IQ_MODE_YUV2BAYER;
    }
    else if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && (pChData->nCtrlFlag & 0x2))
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
}

inline void CameraIspAlgo_3A_IQ_DeInit(IspMidChData_t *pChData)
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

inline void CameraIspAlgo_SnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
}

inline void CameraIspAlgo_RoseSnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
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
    {
        DrvIsp_3A_StatisticDisable(hIsp);
        g_tIspMidHandler.nIspApplySimpleBayerMechanism = 0;
    }
}

static inline int CameraIspAlgo_WDR_AllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, u32 nWidth, u32 nHeight)
{
    u32 nPhysAddr = 0;
    u32 nVirtAddr = 0;
    u32 nMiuAddr = 0;
    u32 nReqSize = IspMLoadGetWdrSize();

    memset(&pChData->tIspWdrBuf, 0, sizeof(FrameBufferInfo_t));

    if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, "ISP_WDR", nReqSize, &nPhysAddr, &nVirtAddr, &nMiuAddr, 1) == -1)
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
    if (pChData->tIspWdrBuf.nMiuAddr)
        CameraFreeDmaBuffer(pChData->nDevId, pChData->tIspWdrBuf.nMiuAddr, pChData->tIspWdrBuf.nVirt, pChData->tIspWdrBuf.nBufSize);

    memset(&pChData->tIspWdrBuf, 0, sizeof(FrameBufferInfo_t));

    return 0;
}

static void CameraIspAlgo_WDR_Init(IspMidChData_t *pChData, u32 nWidth, u32 nHeight)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    MS_BOOL bWdrMultipleFrameEnable;

    if (!pChData || !hIsp)
    {
        ISPMID_ERR("%s ch data:NULL\n", __FUNCTION__);
        return;
    }

    if (!pChData->tIspWdrBuf.nPhysAddr || !pChData->tIspWdrBuf.nMiuAddr)
    {
        ISPMID_ERR("%s Addr is NULL.\n", __FUNCTION__);
        return;
    }

    DrvIsp_Statistics1MiuSel(hIsp, (pChData->tIspWdrBuf.nMiuAddr >= GetMiuSelBoundry()) ? 1 : 0);

    DrvIsp_WDRSetWdrMloadBuffer(hIsp, (pChData->tIspWdrBuf.nMiuAddr + 0xF) & 0x7FFFFFF0);

    DrvIsp_WDRSetWdrLocalSizeEX(hIsp, nWidth, nHeight, 3, 3);

    bWdrMultipleFrameEnable = (IspMid_IsFrameMode(pChData->eRunningMode) == 1) ? 1 : 0;
    DrvIsp_WDRMultipleFrameEnable(hIsp, bWdrMultipleFrameEnable);
}

inline void CameraIspAlgo_WDR_DeInit(IspMidChData_t *pChData)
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

inline void CameraIspAlgo_3A_IQ_Config(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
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

static struct
{
    IspAfWin_t tAfWin;
    u8 bValid;
} g_tAfWinBackup[32];

void CameraIspAlgo_3A_ConfigBackup(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (!pChData || !(pChData->nFlagCus3A & 0x10))
        return;

    memcpy(&g_tAfWinBackup[nSerialCh].tAfWin, &ptIspAttr->tAfWin, sizeof(IspAfWin_t));
    g_tAfWinBackup[nSerialCh].bValid = 1;
}

void CameraIspAlgo_3A_ConfigRestore(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspAfWin_t *ptOld = &g_tAfWinBackup[nSerialCh].tAfWin;
    ISP_AF_WIN tAfWin;
    u32 u32InWidth, u32InHeight;
    int i, j;

    if (!pChData || (ptIspAttr->bCameraReOpen != 1) || !(pChData->nFlagCus3A & 0x10) || !g_tAfWinBackup[nSerialCh].bValid)
        return;

    g_tAfWinBackup[nSerialCh].bValid = 0;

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
        DrvIsp_SetAfWin(hIsp, &tAfWin, i, ptIspAttr->tAfWin.u32InWidth, ptIspAttr->tAfWin.u32InHeight);
    }
}

void CameraIspAlgo_3A_ConfigCheck(u32 nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    if (pChData && pChData->bChEnabled)
        ptIspAttr->bCameraReOpen = 1;
}

inline void CameraIspAlgo_3A_IQ_LoadApiBin(u32 nSerialCh)
{
}

void CameraIspAlgo_DoAe(ISP_DRV_HANDLE isp_drv_handle, IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    AeInfo_t *pAe = &pChData->tAe;
    AeInput_t *ptAeInput = &g_IspAlgoInput.ae;
    unsigned int nVifCh;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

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
                    pChData->nDebandBackupFps = ptAeInput->CurFPS;
                    CameraDebugSetSensorFPS(nVifCh, pAe->tAeOutput.DebandFPS);
                }
            }
            else
            {
                if (pChData->nDebandBackupFps)
                {
                    CameraDebugSetSensorFPS(nVifCh, pChData->nDebandBackupFps);
                    pChData->nDebandBackupFps = 0;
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

static inline void CameraISP_SyncIqDirtyShd(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx)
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

static inline void CameraISP_UpdateIqDirtyShd(IspMidChData_t *pChData)
{
    IqInfo_t *pIqDst = &pChData->tIq[pChData->ntIq_active_index];

    memcpy(pIqDst->tIqOutput.tIsp.dirtyShd, pIqDst->tIqOutput.tIsp.dirty, sizeof(pIqDst->tIqOutput.tIsp.dirtyShd));

    memcpy(pIqDst->tIqOutput.tMload.dirtyShd, pIqDst->tIqOutput.tMload.dirty, sizeof(pIqDst->tIqOutput.tMload.dirtyShd));
}

static inline void CameraISP_UpdateIqShdPerFrame(IspMidChData_t *pChData)
{
    HalIspRegShadowPerFrame_t *pIqSrc, *pIqDst;

    pIqSrc = &pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.ShdPerFrame;

    pIqDst = &pChData->tIqShdPerFrame[pChData->ntIqPerFrame_active_index];

    memcpy(pIqDst, pIqSrc, sizeof(HalIspRegShadowPerFrame_t));
}

static inline void CameraISP_UpdateIqTableISP(IqInfo_t *pIqDst, IqInfo_t *pIqSrc)
{
    memcpy(&pIqDst->tIqOutput.tIsp, &pIqSrc->tIqOutput.tIsp, sizeof(DrvIspShd_t));
}

static inline void CameraISP_UpdateIqTableSCL(IqInfo_t *pIqDst, IqInfo_t *pIqSrc)
{
    memcpy(&pIqDst->tIqOutput.tScl, &pIqSrc->tIqOutput.tScl, sizeof(DrvSclShd_t));
}

static inline void CameraISP_UpdateIqTableMload(IqInfo_t *pIqDst, IqInfo_t *pIqSrc)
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

static inline void CameraISP_UpdateIqTable(IspMidChData_t *pChData, CameraUpdateIqTbl_e eTblIdx)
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

static void CameraIspAlgo_SetWbGain(IqInfo_t *pIq, AwbInfo_t *pAwb)
{
    MS_U32 anGain[4];

    if (IqGetAwbAlign(pIq->hIq, anGain))
    {
        pIq->tIqOutput.tIsp.Shd.wbg.r_gain = anGain[0];
        pIq->tIqOutput.tIsp.Shd.wbg.gr_gain = anGain[1];
        pIq->tIqOutput.tIsp.Shd.wbg.gb_gain = anGain[2];
        pIq->tIqOutput.tIsp.Shd.wbg.b_gain = anGain[3];
        return;
    }

    pIq->tIqOutput.tIsp.Shd.wbg.r_gain = pAwb->tAwbOutput.tGain.nRgain;
    pIq->tIqOutput.tIsp.Shd.wbg.gr_gain = pAwb->tAwbOutput.tGain.nGrgain;
    pIq->tIqOutput.tIsp.Shd.wbg.gb_gain = pAwb->tAwbOutput.tGain.nGbgain;
    pIq->tIqOutput.tIsp.Shd.wbg.b_gain = pAwb->tAwbOutput.tGain.nBgain;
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
    CameraIspAlgo_SetWbGain(pIq, pAwb);

    ptIqInput->nSize = sizeof(IqInput_t);
    ptIqInput->nFrameCount = pChData->nFrameCount;
    ptIqInput->nBV = pAe->tAeOutput.i4BVx16384;
    ptIqInput->nGMBlendRatio = pAe->tAeOutput.GMBlendRatio;
    ptIqInput->nTotalGain = (pAe->tAeOutput.SensorGain * pAe->tAeOutput.IspGain + 512) >> 10;
    ptIqInput->nIspGain = pAe->tAeOutput.IspGain;
    ptIqInput->nIspGainHDR = pAe->tAeOutput.IspGainHDR;
    ptIqInput->nShutter = pAe->tAeOutput.Shutter;
    ptIqInput->nChipTemp = 36;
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

    if (pChData->tIspAttr.nIspSimpleBayerMode)
    {
        ptIqInput->nMode = IQ_MODE_YUV2BAYER;
    }
    else if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && (pChData->nCtrlFlag & 0x2))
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
    CameraIspAlgo_SetWbGain(pIq, pAwb);

    ptIqInput->nSize = sizeof(IqInput_t);
    ptIqInput->nBV = pAe->tAeOutput.i4BVx16384;
    ptIqInput->nGMBlendRatio = pAe->tAeOutput.GMBlendRatio;
    ptIqInput->nFrameCount = pChData->nFrameCount;
    ptIqInput->nTotalGain = (pAe->tAeOutput.SensorGain * pAe->tAeOutput.IspGain + 512) >> 10;
    ptIqInput->nIspGain = pAe->tAeOutput.IspGain;
    ptIqInput->nIspGainHDR = pAe->tAeOutput.IspGainHDR;
    ptIqInput->nShutter = pAe->tAeOutput.Shutter;
    ptIqInput->nChipTemp = 36;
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

    if (pChData->tIspAttr.nIspSimpleBayerMode)
    {
        ptIqInput->nMode = IQ_MODE_YUV2BAYER;
    }
    else if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && (pChData->nCtrlFlag & 0x2))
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
    u32 u32IRGain = 1024;

    if (!pChData)
    {
        ISPMID_ERR("%s, ch data:NULL\n", __FUNCTION__);
        return;
    }

    pIq = &pChData->tIq[pChData->ntIq_active_index];

    if (IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId))
        u32IRGain = pAe->tAeOutput.IRGain;

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = pAe->tAeOutput.IspGainHDR;
        pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = pAe->tAeOutput.IspGain;
        pIq->tIqOutput.tIsp.Shd.isp_gain_post = u32IRGain;
    }
    else if (IspMid_IsRGBIRType(pChData->tIspAttr.eSnrRgbIrId))
    {
        pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = 1024;
        pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = 1024;
        pIq->tIqOutput.tIsp.Shd.isp_gain_post = (pAe->tAeOutput.IspGain * u32IRGain + 512) >> 10;
    }
    else
    {
        pIq->tIqOutput.tIsp.Shd.isp_gain_p0 = pAe->tAeOutput.IspGain;
        pIq->tIqOutput.tIsp.Shd.isp_gain_p1 = 1024;
        pIq->tIqOutput.tIsp.Shd.isp_gain_post = 1024;
    }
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
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG0FS", nForceRun | (u32IspShadowFrmCntDiff << 16));
    }
    else if (eCameraShadowGroup == eCameraIqGroup0_FE)
    {
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG0FE", nForceRun | (u32IspShadowFrmCntDiff << 16));
    }
    else if (eCameraShadowGroup == eCameraIqGroup1_FS)
    {
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG1FS", nForceRun | (u32IspShadowFrmCntDiff << 16));
    }
    else if (eCameraShadowGroup == eCameraIqGroup1_FE)
    {
        eResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspShadowFrmCntDiff, IspMidWqApplyIqShadow, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "IqSG1FE", nForceRun | (u32IspShadowFrmCntDiff << 16));
    }

    return eResult;
}

void IspMidWqApplyDGain(void *pParam)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;
    void *pTempAddr;
    IQ_WBG_CFG *pWBG;
    u32 u32Gain_P0, u32Gain_P1, u32Gain_Post, u32Gain_P0_Pre;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData;

    if (!hIsp)
        return;

    pChData = g_tIspMidHandler.pChData[ptParam->IspParam_t.uCH];
    if (!pChData || !pChData->bChEnabled)
        return;

    pChData->nApplyDGainResult = 0;

    pTempAddr = ptParam->IspParam_t.data;
    pWBG = (IQ_WBG_CFG *)pTempAddr;
    pTempAddr += sizeof(IQ_WBG_CFG);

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

    if (pChData->tIspAttr.nIspSimpleBayerMode)
    {
        pWBG->r_gain = 1024;
        pWBG->gr_gain = 1024;
        pWBG->gb_gain = 1024;
        pWBG->b_gain = 1024;

        u32Gain_P0_Pre = 1024;
        u32Gain_P0 = 1024;
        u32Gain_P1 = 1024;
        u32Gain_Post = 1024;
    }

    DrvIsp_ApplyDGain(hIsp, pWBG, u32Gain_P0_Pre, u32Gain_P0, u32Gain_P1, u32Gain_Post);
}

inline IspMidWorkResult_e CameraIsp_AddDGainWorkQueue(u32 nSerialCh, IspMidChData_t *pChData, u64 uFrameID, u32 u32Dgain_Frm_Cnt_Diff)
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

    return IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Dgain_Frm_Cnt_Diff, IspMidWqApplyDGain, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "DGain", IspMid_IsFrameMode((CameraMode_e)pChData->tIspAttr.eMode) | (u32Dgain_Frm_Cnt_Diff << 16));
}

inline void IspMidApplyDGainMode(u16 nDgainMode)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IQ_WBG_CFG tWbg;
    u32 u32Gain_P0, u32Gain_P1, u32Gain_Post, u32Gain_P0_Pre;

    if (!hIsp)
    {
        ISPMID_ERR("%s, NULL handle!\n", __FUNCTION__);
        return;
    }

    memset(&tWbg, 0, sizeof(IQ_WBG_CFG));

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

    DrvIsp_ApplyDGain(hIsp, &tWbg, u32Gain_P0_Pre, u32Gain_P0, u32Gain_P1, u32Gain_Post);
}

inline void IspMidWqSetSensorShutter(void *pParam)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;

    if (!(g_nIspSkipFuncFlag & 0x1))
    {
        DrvSensorSetUs(ptParam->SensorParam_t.uCH, ptParam->SensorParam_t.uShutter);
    }
}

inline void IspMidWqSetSensorGain(void *pParam)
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

    nForceRun = IspMid_IsFrameMode((CameraMode_e)pChData->tIspAttr.eMode);
    pAe = &pChData->tAe;

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        if (pChData->nEnIspHdrIMI && (pChData->nFrameCount < 11))
        {
            SensorShutterInfo_t tTempShutterInfo;
            u32 nTempMax;

            DrvSensorGetShutterInfo(nVifCh, &tTempShutterInfo);
            nTempMax = (tTempShutterInfo.max >> 2) / 545;

            if (pAe->tAeOutput.ShutterHDR > nTempMax)
            {
                pAe->tAeOutput.ShutterHDR = nTempMax;
                CamOsPrintf("\n[FixedShutter_S] %d-", nTempMax);

                if (pAe->tAeOutput.Shutter > nTempMax * 10)
                {
                    pAe->tAeOutput.Shutter = nTempMax * 10;
                    CamOsPrintf("\n[FixedShutter_L] %d-", nTempMax * 10);
                }
            }
        }

        tIspMidWorkParam.SensorParam_t.uCH = nVifCh;
        tIspMidWorkParam.SensorParam_t.uGain = pAe->tAeOutput.SensorGainHDR;
        tIspMidWorkParam.SensorParam_t.uShutter = pAe->tAeOutput.ShutterHDR;
        nResult = IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Shutter_Frm_Cnt_Diff, IspMidWqSetSensorShutter, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, "ShutterS", nForceRun | (u32Shutter_Frm_Cnt_Diff << 16));
        nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Gain_Frm_Cnt_Diff, IspMidWqSetSensorGain, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, "GainS", nForceRun | (u32Gain_Frm_Cnt_Diff << 16));

        nVifCh += CameraIsp_GetVifHdrChOffset();
        strcpy(stShutter, "ShutterL");
        strcpy(stGain, "GainL");
    }

    tIspMidWorkParam.SensorParam_t.uCH = nVifCh;
    tIspMidWorkParam.SensorParam_t.uGain = pAe->tAeOutput.SensorGain;
    tIspMidWorkParam.SensorParam_t.uShutter = pAe->tAeOutput.Shutter;

    nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Shutter_Frm_Cnt_Diff, IspMidWqSetSensorShutter, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, stShutter, nForceRun | (u32Shutter_Frm_Cnt_Diff << 16));
    nResult |= IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Gain_Frm_Cnt_Diff, IspMidWqSetSensorGain, ISPMID_WORK_PARAM_TYPE_SENSOR, &tIspMidWorkParam, stGain, nForceRun | (u32Gain_Frm_Cnt_Diff << 16));

    return nResult ? ISPMID_WORK_FAIL : ISPMID_WORK_OK;
}

void IspWqIspApplyAeOutputParam(void *pParam)
{
    IspMidWorkParam_t *ptParam = (IspMidWorkParam_t *)pParam;
    IspMidChData_t *pChData;
    AeInfo_t *pAe;

    if (ptParam->AeOutputParam_t.uCH >= 32)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 4284);
        return;
    }

    pChData = g_tIspMidHandler.pChData[ptParam->AeOutputParam_t.uCH];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 4291);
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

    if (nChSerialNum >= 32)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 4323);
        return;
    }

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 4329);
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

    IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32IspAeOutputParamFrameDiff, IspWqIspApplyAeOutputParam, ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, &tIspMidWorkParam, "AeOutParam", IspMid_IsFrameMode((CameraMode_e)pChData->tIspAttr.eMode) | (u32IspAeOutputParamFrameDiff << 16));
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

    if (IspMid_IsEnableHdrPipe(pChData->eRunningMode) && ((nVifCh == 0) || (nVifCh == 4) || (nVifCh == 8) || (nVifCh == 12)))
    {
        DrvSensorAeNotify(nVifCh, eNofityFrameType);

        nVifCh += CameraIsp_GetVifHdrChOffset();
    }

    DrvSensorAeNotify(nVifCh, eNofityFrameType);
}

void CameraIspAlgo_AWB_SwitchSourceHdrPipe(u32 nSerialCh, IspMidChData_t *pChData)
{
    MS_BOOL bAWB_En = 0, bHisto_En = 0, bLongFrame;
    ISP_AWB_SOURCE_SELECT eIsp_AWB_Source;
    ISP_HISTO_SOURCE_SELECT eIsp_Histo_Source;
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

    DrvIsp_Histo_GetStatsEnable(hIsp, &bHisto_En, 0);

    if (bHisto_En)
    {
        DrvIsp_Histo_StatsEnable(hIsp, 0, 0);
    }
    else
    {
        if (pChData->bIspHistoNextFrameEnable == 1)
        {
            DrvIsp_Histo_StatsEnable(hIsp, 1, 0);
        }
        else
        {
            DrvIsp_Histo_GetSourceSelect(hIsp, &eIsp_Histo_Source, 0);
            eIsp_Histo_Source = (eIsp_Histo_Source == HISTO_SOURCE_FROM_P0_WBG_BF_HDR) ? HISTO_SOURCE_FROM_P1_WBG_BF_HDR : HISTO_SOURCE_FROM_P0_WBG_BF_HDR;

            DrvIsp_Histo_StatisticConfigHDR(hIsp, &pChData->tIspAttr, eIsp_Histo_Source, 0);
            bLongFrame = (eIsp_Histo_Source == HISTO_SOURCE_FROM_P1_WBG_BF_HDR) ? 1 : 0;
            DrvIsp_Histo_SwitchHwBuffForHdrPipe(hIsp, bLongFrame, 0);
        }

        pChData->bIspHistoNextFrameEnable = (pChData->bIspHistoNextFrameEnable + 1) & 0x1;
    }
}

static inline void CameraIspAlgo_AWB_SwitchSourceHdrPipeFrameMode(u32 nSerialCh, IspMidChData_t *pChData)
{
    MS_BOOL bLongFrame;
    ISP_AWB_SOURCE_SELECT eIsp_AWB_Source_New;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pChData || !pChData->bChEnabled || !hIsp)
        return;

    if (!IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        return;

    eIsp_AWB_Source_New = (pChData->eAwbSrcSel == AWB_SOURCE_P0_OBC_BF_HDR) ? AWB_SOURCE_P1_OBC_BF_HDR : AWB_SOURCE_P0_OBC_BF_HDR;

    DrvIsp_AWB_StatisticConfigHDR(hIsp, &pChData->tIspAttr, eIsp_AWB_Source_New);
    bLongFrame = (eIsp_AWB_Source_New == AWB_SOURCE_P1_OBC_BF_HDR) ? 1 : 0;
    DrvIsp_AWB_SwitchHwBuffForHdrPipe(hIsp, bLongFrame);

    pChData->eAwbSrcSel = eIsp_AWB_Source_New;
}

static inline void CameraIspAlgo_Histo_SwitchSourceHdrPipeFrameMode(u32 nSerialCh, IspMidChData_t *pChData)
{
    MS_BOOL bLongFrame;
    ISP_HISTO_SOURCE_SELECT eIsp_Histo_Source_New;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pChData || !pChData->bChEnabled || !hIsp)
        return;

    if (!IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        return;

    eIsp_Histo_Source_New = (pChData->eHistoSrcSel == HISTO_SOURCE_FROM_P0_WBG_BF_HDR) ? HISTO_SOURCE_FROM_P1_WBG_BF_HDR : HISTO_SOURCE_FROM_P0_WBG_BF_HDR;

    DrvIsp_Histo_StatisticConfigHDR(hIsp, &pChData->tIspAttr, eIsp_Histo_Source_New, 0);
    bLongFrame = (eIsp_Histo_Source_New == HISTO_SOURCE_FROM_P1_WBG_BF_HDR) ? 1 : 0;
    DrvIsp_Histo_SwitchHwBuffForHdrPipe(hIsp, bLongFrame, 0);

    pChData->eHistoSrcSel = eIsp_Histo_Source_New;
}

static void SensorFrameDoneProc(void *pData, void *pParam, void *pParam_MappingVifId)
{
    IspMidHandle_t *ptIspMidHandler = (IspMidHandle_t *)pData;
    u32 nSensorId = (u32)pParam;
    unsigned int n;
    IspMidChData_t *pChData;
    u8 nVifCh;

    CamOsMutexLock(&ptIspMidHandler->tGlobalLock);

    for (n = 0; n < 32; n++)
    {
        pChData = ptIspMidHandler->pChData[n];
        if (pChData && pChData->bChEnabled
            && (pChData->nSensorID == nSensorId))
        {
            nVifCh = CameraIsp_GetVifChBySensorId(nSensorId);

            if (IspMid_IsFrameMode(pChData->eRunningMode)
                && (!IspMid_IsEnableHdrPipe(pChData->eRunningMode) || (((u32)pParam_MappingVifId + nVifCh) != CameraIsp_GetVifHdrChOffset())))
            {
                if (pChData->nCtrlFlag & 0x10)
                {
                    pChData->nCurSensorFID = DrvVif_GetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));
                    IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nCurSensorFID, ISPMID_WORK_PARAM_TYPE_SENSOR, 1);
                    CameraIsp_SensorAeNotify(nVifCh, pChData, SENSOR_FRAME_ACTIVE);
                }
                break;
            }
        }
    }

    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);
}

static void SensorFrameDoneISR(void *pData)
{
    IspMidHandle_t *ptIspMidHandler = &g_tIspMidHandler;
    int nRet;
    u32 nSensorId = 0, nVifCh = 0, nVifPhy = (u32)pData;
    u8 nGroupID = 0, nDevID, nPlaneID;

    if (nVifPhy < 16)
    {
        DrvVif_GetVifChnByPipe(nVifPhy % 8, &nVifCh);
        nDevID = DrvVif_ChnID2DevID(nVifCh);
        DrvVif_Dev2GroupID(nDevID, &nGroupID);
        DrvVif_GetDev2SNRPadID(nGroupID, nDevID, (u8 *)&nSensorId, &nPlaneID);

        ISPMID_INFO("\n[SFDI]VifPhy=%d, VifCh=%d, SensorId=%d, PlaneId=%d, DevId=%d", nVifPhy, nVifCh, nSensorId, nPlaneID, nDevID);
        if ((nSensorId < 4) && (nVifCh < 16))
        {
            nRet = IspMidThreadWqAdd(&ptIspMidHandler->tSensorWorkQ, SensorFrameDoneProc, ptIspMidHandler, (void *)nSensorId, pData);

            if (nRet < 0)
            {
                ISPMID_ERR("%s, error! nRet=%d, SnrWQ=0x%x, Hand=0x%x, Id=%d, WdmaId=%d, VifCh=%d\n", __FUNCTION__, nRet, &ptIspMidHandler->tSensorWorkQ, ptIspMidHandler, nSensorId, nVifPhy, nVifCh);
                ISPMID_ERR("pData=%d, gHand=0x%x, gSnrWQ=0x%x\n", pData, &g_tIspMidHandler, &g_tIspMidHandler.tSensorWorkQ);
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

    u32Cur_Frame_Cnt = pChData->nFrameCount % pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal;

    if (pChData->nCtrlFlag & 0x33)
        CameraIspAlgo_UpdateIQ(pChData, &pChData->tRefStatisticsBuf, pChData->nFrameCount);

    u32SensorExist = IspMid_IsSensorBindExist(pChData->nSensorID);
    if (u32SensorExist)
    {
        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

        pChData->nCurSensorFID = DrvVif_GetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));

        u32NextIqShadowFrmCntDiff = ((pChData->tSrInfo.nAEGainDelay < pChData->tSrInfo.nAEShutterDelay) ? pChData->tSrInfo.nAEShutterDelay : pChData->tSrInfo.nAEGainDelay) + 1;

        pChData->nLast3ASensorFID = pChData->nCurSensorFID;

        u64NextSensorFID = CameraIspAlgo_AlignNextSensorFID(pChData, u32NextIqShadowFrmCntDiff);
    }
    else
    {
        pChData->nCurSensorFID = 0;
        u32NextIqShadowFrmCntDiff = 1;
        u64NextSensorFID = pChData->nFrameCount;
        pChData->nLast3ASensorFID = 0;
    }

    if ((bCus3AProcFlag || ((1 << u32Cur_Frame_Cnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe)) && ((pChData->nCtrlFlag & 0x10) || u8Sync3aMode) && pChData->tAe.tAeOutput.Change)
    {
        if (u32SensorExist && !IspMid_IsBypassSensorSetting(nCh, pChData))
        {
            if (CameraIsp_AddSensorShutterGainWorkQueue(nVifCh, pChData, u64NextSensorFID, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->tIsp_3A_FrameCnt.uGainFrmCntDiff) == ISPMID_WORK_FAIL)
            {
                ISPMID_DBG("[%d]Add ShutterGain WQ fail, Add[%lld + %d], Execute[%lld]\n", nCh, u64NextSensorFID, pChData->tIsp_3A_FrameCnt.uShutterFrmCntDiff, pChData->nCurSensorFID);
            }
        }
    }

    if ((pChData->nCtrlFlag & 0x3) && (pChData->IqNE0.dummy2 != 0xDB))
    {
        if (pChData->tIspAttr.nIspSimpleBayerMode)
        {
            if (CameraIsp_AddIqShadowWorkQueue(nCh, pChData, u64NextSensorFID, u32NextIqShadowFrmCntDiff, eCameraIqGroup0_FS) == ISPMID_WORK_FAIL)
            {
                ISPMID_DBG("[%d]Add IQG0FS WQ fail, Add[%lld + %d], Execute[%lld]\n", nCh, u64NextSensorFID, u32NextIqShadowFrmCntDiff, pChData->u64CtxProcFrameID);
            }
        }
        else
        {
            if (CameraIsp_AddDGainWorkQueue(nCh, pChData, u64NextSensorFID, u32NextIqShadowFrmCntDiff) == ISPMID_WORK_FAIL)
            {
                ISPMID_DBG("[%d]Add DGain WQ fail, Add[%lld + %d], Execute[%lld]\n", nCh, u64NextSensorFID, u32NextIqShadowFrmCntDiff, pChData->u64CtxProcFrameID);
            }

            if (CameraIsp_AddIqShadowWorkQueue(nCh, pChData, u64NextSensorFID, u32NextIqShadowFrmCntDiff, eCameraIqGroup0_FS) == ISPMID_WORK_FAIL)
            {
                ISPMID_DBG("[%d]Add IQG0FS WQ fail, Add[%lld + %d], Execute[%lld]\n", nCh, u64NextSensorFID, u32NextIqShadowFrmCntDiff, pChData->u64CtxProcFrameID);
            }

            if (CameraIsp_AddIqShadowWorkQueue(nCh, pChData, u64NextSensorFID, u32NextIqShadowFrmCntDiff, eCameraIqGroup0_FE) == ISPMID_WORK_FAIL)
            {
                ISPMID_DBG("[%d]Add IQG0FE WQ fail, Add[%lld + %d], Execute[%lld]\n", nCh, u64NextSensorFID, u32NextIqShadowFrmCntDiff, pChData->u64CtxProcFrameID);
            }
        }
    }

    if ((bCus3AProcFlag || ((1 << u32Cur_Frame_Cnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe)) && ((pChData->nCtrlFlag & 0x10) || u8Sync3aMode))
    {
        CameraISP_AddAeOutputParamWorkQueue(nCh, pChData, (u32)(pChData->nFrameCount + 1), 0);
    }

    return 0;
}

#define ISPMID_SYNC3A_GROUP_MAX 16
#define ISPMID_SYNC3A_CH_MAX 8
#define ISPMID_SYNC3A_AWB_LINE 90
#define ISPMID_SYNC3A_AWB_LINE_SIZE 384
#define ISPMID_SYNC3A_HISTO_BIN 128

typedef struct
{
    u32 nChNum;
    u32 nArrived;
    u32 nWdrArrived;
    u8 anCh[ISPMID_SYNC3A_CH_MAX];
    IspAllStats_t atStats[ISPMID_SYNC3A_CH_MAX];
} IspMidSync3AGroup_t;

static IspMidSync3AGroup_t g_tSync3AGroup[ISPMID_SYNC3A_GROUP_MAX];

u8 IspMid_IsSync3AMode(IspMidChData_t *pChData)
{
    return pChData && pChData->nSync3AGroupId && pChData->nSync3AType;
}

static IspMidSync3AGroup_t *IspMid_GetSync3AGroup(IspMidChData_t *pChData)
{
    return &g_tSync3AGroup[pChData->nSync3AGroupId - 1];
}

static u8 IspMid_IsBypassSensorSetting(u32 nCh, IspMidChData_t *pChData)
{
    if (!IspMid_IsSync3AMode(pChData) || !(pChData->nSync3AType & eCameraSync3A_1stSnrOnly))
        return 0;

    return nCh != IspMid_GetSync3AGroup(pChData)->anCh[0];
}

static void CameraIsp_Sync3aRefreshFrameStatsInfo(IspMidChData_t *pChData)
{
    if (IspMid_IsSync3AMode(pChData))
        IspMid_GetSync3AGroup(pChData)->nArrived = 0;
}

static void CameraIsp_Sync3AInit(u32 nSerialCh, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    IspMidSync3AGroup_t *pGroup;
    u32 i;

    pChData->nSync3AGroupId = 0;
    pChData->nSync3AType = 0;

    if (!pOpenAttr->nChGroupID || (pOpenAttr->nChGroupID > ISPMID_SYNC3A_GROUP_MAX) || !IspMid_IsFrameMode(pOpenAttr->eMode))
        return;

    pGroup = &g_tSync3AGroup[pOpenAttr->nChGroupID - 1];
    if (pGroup->nChNum >= ISPMID_SYNC3A_CH_MAX)
    {
        ISPMID_ERR("[%s] group %d has more than %d channels\n", __FUNCTION__, pOpenAttr->nChGroupID, ISPMID_SYNC3A_CH_MAX);
        return;
    }

    pChData->nSync3AGroupId = pOpenAttr->nChGroupID;
    pChData->nSync3AType = pOpenAttr->nChSync3AType;

    for (i = pGroup->nChNum; i && (pGroup->anCh[i - 1] > nSerialCh); i--)
        pGroup->anCh[i] = pGroup->anCh[i - 1];
    pGroup->anCh[i] = nSerialCh;
    pGroup->nChNum++;
    pGroup->nArrived = 0;
    pGroup->nWdrArrived = 0;
}

static void CameraIsp_Sync3ADeinit(u32 nSerialCh, IspMidChData_t *pChData)
{
    IspMidSync3AGroup_t *pGroup;
    u32 i, j;

    if (!pChData->nSync3AGroupId)
        return;

    pGroup = IspMid_GetSync3AGroup(pChData);
    for (i = 0, j = 0; i < pGroup->nChNum; i++)
    {
        if (pGroup->anCh[i] != nSerialCh)
            pGroup->anCh[j++] = pGroup->anCh[i];
    }
    pGroup->nChNum = j;
    pGroup->nArrived = 0;
    pGroup->nWdrArrived = 0;

    pChData->nSync3AGroupId = 0;
    pChData->nSync3AType = 0;
}

static void CameraIspAlgo_MergeAeStats(IspMidSync3AGroup_t *pGroup)
{
    IspAllStats_t *ptOut = &pGroup->atStats[0];
    u32 i, n, nSum, nSum1;

    for (n = 0; n < pGroup->nChNum; n++)
    {
        if (!pGroup->atStats[n].pAE0 || !pGroup->atStats[n].pHisto0 || !pGroup->atStats[n].pHisto0_Short_Frame)
            return;
    }

    for (i = 0; i < 4096; i++)
    {
        nSum = 0;
        for (n = 0; n < pGroup->nChNum; n++)
            nSum += ((u8 *)pGroup->atStats[n].pAE0)[i];
        ((u8 *)ptOut->pAE0)[i] = nSum / pGroup->nChNum;
    }

    for (i = 0; i < ISPMID_SYNC3A_HISTO_BIN; i++)
    {
        nSum = 0;
        nSum1 = 0;
        for (n = 0; n < pGroup->nChNum; n++)
        {
            nSum += ((u16 *)pGroup->atStats[n].pHisto0)[i];
            nSum1 += ((u16 *)pGroup->atStats[n].pHisto0_Short_Frame)[i];
        }
        ((u16 *)ptOut->pHisto0)[i] = (nSum > 0xFFFF) ? 0xFFFF : nSum;
        ((u16 *)ptOut->pHisto0_Short_Frame)[i] = (nSum1 > 0xFFFF) ? 0xFFFF : nSum1;
    }
}

static void CameraIspAlgo_MergeAwbStats(IspMidSync3AGroup_t *pGroup)
{
    IspAllStats_t *ptOut = &pGroup->atStats[0];
    IspAllStats_t *ptIn;
    u32 i, n;

    for (n = 0; n < pGroup->nChNum; n++)
    {
        if (!pGroup->atStats[n].pAWB || !pGroup->atStats[n].pAWB_short_frame)
            return;
    }

    for (i = 0; i < ISPMID_SYNC3A_AWB_LINE; i++)
    {
        ptIn = &pGroup->atStats[i % pGroup->nChNum];
        if (ptIn == ptOut)
            continue;

        memcpy((u8 *)ptOut->pAWB + i * ISPMID_SYNC3A_AWB_LINE_SIZE, (u8 *)ptIn->pAWB + i * ISPMID_SYNC3A_AWB_LINE_SIZE, ISPMID_SYNC3A_AWB_LINE_SIZE);
        memcpy((u8 *)ptOut->pAWB_short_frame + i * ISPMID_SYNC3A_AWB_LINE_SIZE, (u8 *)ptIn->pAWB_short_frame + i * ISPMID_SYNC3A_AWB_LINE_SIZE, ISPMID_SYNC3A_AWB_LINE_SIZE);
    }
}

static void CameraIspAlgo_WdrStitchLpf(u32 nCh, IspMidChData_t *pChData)
{
    IspMidSync3AGroup_t *pGroup;
    IspMidChData_t *pMember;
    IqStitchInput_t tInput;
    u32 i;

    if (!pChData->nSync3AGroupId || (g_nIspSkipFuncFlag & 0x10000))
        return;

    pGroup = IspMid_GetSync3AGroup(pChData);
    if ((pGroup->nChNum < 2) || (pGroup->nChNum > IQ_STITCH_DEV_MAX))
        return;

    for (i = 0; i < pGroup->nChNum; i++)
    {
        if (pGroup->anCh[i] == nCh)
            pGroup->nWdrArrived |= 1 << i;
    }

    if (pGroup->nWdrArrived != ((1 << pGroup->nChNum) - 1))
        return;

    pGroup->nWdrArrived = 0;

    pMember = g_tIspMidHandler.pChData[pGroup->anCh[0]];
    if (!pMember || !IqIsStitchLPFEnabled(pMember->tIq[pMember->ntIq_active_index].hIq))
        return;

    memset(&tInput, 0, sizeof(tInput));
    tInput.nHoriNum = pGroup->nChNum;
    for (i = 0; i < pGroup->nChNum; i++)
    {
        pMember = g_tIspMidHandler.pChData[pGroup->anCh[i]];
        if (!pMember || !pMember->tIspWdrBuf.nVirt || (pMember->tIspAttr.u16IQWidth != pChData->tIspAttr.u16IQWidth) || (pMember->tIspAttr.u16IQHeight != pChData->tIspAttr.u16IQHeight))
            return;

        tInput.pWdrStatis[i] = (MS_U32 *)(pMember->tIspWdrBuf.nVirt + ((pMember->tIspWdrBuf.nMiuAddr + 0xF) & 0x7FFFFFF0) - pMember->tIspWdrBuf.nMiuAddr);
        g_tIspMidHandler.tMemAlloc.flush_cache((void *)pMember->tIspWdrBuf.nVirt, pMember->tIspWdrBuf.nBufSize);
    }

    pMember = g_tIspMidHandler.pChData[pGroup->anCh[0]];
    DoIqStitchLPF(pMember->tIq[pMember->ntIq_active_index].hIq, &tInput);

    for (i = 0; i < pGroup->nChNum; i++)
    {
        pMember = g_tIspMidHandler.pChData[pGroup->anCh[i]];
        g_tIspMidHandler.tMemAlloc.flush_cache((void *)pMember->tIspWdrBuf.nVirt, pMember->tIspWdrBuf.nBufSize);
    }
}

static void CameraIspAlgo_BackupHdrAwbHistoStatistic(IspMidChData_t *pChData);

static u8 CameraIsp_Sync3ACollectStats(u32 nCh, IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    IspMidSync3AGroup_t *pGroup = IspMid_GetSync3AGroup(pChData);
    IspAllStats_t *ptRef = &pChData->tRefStatisticsBuf;
    IspAllStats_t tOld = *ptRef;
    IspMidChData_t *pMember;
    u8 bMergeAe = (pChData->nSync3AType & eCameraSync3A_AE) && !pChData->nAeStatsPostProc;
    u8 bMergeAwb = (pChData->nSync3AType & eCameraSync3A_AWB) && !pChData->nAwbStatsPostProc;
    u32 i;

    *ptRef = *ptStats;
    if (bMergeAe && tOld.pAE0)
    {
        ptRef->pAE0 = tOld.pAE0;
        ptRef->pHisto0 = tOld.pHisto0;
        ptRef->pHisto0_Short_Frame = tOld.pHisto0_Short_Frame;
    }
    if (bMergeAwb && tOld.pAWB)
    {
        ptRef->pAWB = tOld.pAWB;
        ptRef->pAWB_short_frame = tOld.pAWB_short_frame;
    }

    for (i = 0; i < pGroup->nChNum; i++)
    {
        if (pGroup->anCh[i] == nCh)
        {
            pGroup->atStats[i] = *ptStats;
            pGroup->nArrived |= 1 << i;
        }
    }

    if (pGroup->nArrived != ((1 << pGroup->nChNum) - 1))
        return 0;

    pGroup->nArrived = 0;

    if (bMergeAe)
        CameraIspAlgo_MergeAeStats(pGroup);
    if (bMergeAwb)
        CameraIspAlgo_MergeAwbStats(pGroup);

    for (i = 0; i < pGroup->nChNum; i++)
    {
        pMember = g_tIspMidHandler.pChData[pGroup->anCh[i]];
        if (!pMember)
            continue;

        if (bMergeAe)
        {
            pMember->tRefStatisticsBuf.pAE0 = pGroup->atStats[0].pAE0;
            pMember->tRefStatisticsBuf.pHisto0 = pGroup->atStats[0].pHisto0;
            pMember->tRefStatisticsBuf.pHisto0_Short_Frame = pGroup->atStats[0].pHisto0_Short_Frame;
        }
        if (bMergeAwb)
        {
            pMember->tRefStatisticsBuf.pAWB = pGroup->atStats[0].pAWB;
            pMember->tRefStatisticsBuf.pAWB_short_frame = pGroup->atStats[0].pAWB_short_frame;
        }

        CameraIspAlgo_BackupHdrAwbHistoStatistic(pMember);
    }

    return 1;
}

static void CameraIsp_Sync3AApplyResult(u32 nMasterCh, IspMidChData_t *pMaster, MS_BOOL bCus3AProcFlag)
{
    IspMidSync3AGroup_t *pGroup = IspMid_GetSync3AGroup(pMaster);
    IspMidChData_t *pMember;
    u32 nCtrlFlag;
    u32 i;

    for (i = 0; i < pGroup->nChNum; i++)
    {
        pMember = g_tIspMidHandler.pChData[pGroup->anCh[i]];
        if ((pGroup->anCh[i] == nMasterCh) || !pMember || !pMember->bChEnabled)
            continue;

        nCtrlFlag = pMember->nCtrlFlag;

        if (pMaster->nSync3AType & eCameraSync3A_AE)
        {
            pMember->tAe.tAeOutput = pMaster->tAe.tAeOutput;
            pMember->nCtrlFlag &= ~0x10;
        }
        if (pMaster->nSync3AType & eCameraSync3A_AWB)
        {
            pMember->tAwb.tAwbOutput = pMaster->tAwb.tAwbOutput;
            pMember->nCtrlFlag &= ~0x20;
        }
        pMember->bForceIqUpdate |= pMaster->bForceIqUpdate;

        CameraIspAlgo_IQProcFrame(pGroup->anCh[i], pMember, bCus3AProcFlag, (pMaster->nSync3AType & eCameraSync3A_AE) && (nCtrlFlag & 0x10));

        pMember->nCtrlFlag = nCtrlFlag;
    }
}

static void CameraIsp_Sync3AProcFrame(IspMidChData_t *pChData)
{
    IspMidSync3AGroup_t *pGroup = IspMid_GetSync3AGroup(pChData);
    u32 nMasterCh = pGroup->anCh[0];
    IspMidChData_t *pMaster = g_tIspMidHandler.pChData[nMasterCh];
    IspMidChData_t *pMember;
    u32 nBypass;
    u32 i;

    if (!pMaster || !pMaster->bChEnabled)
        return;

    if ((pMaster->nCtrlFlag & 0x70) && (pMaster->nFlagCus3A & 0x1A))
    {
        nBypass = pMaster->nSync3AType & (eCameraSync3A_AE | eCameraSync3A_AWB);
        if (nBypass != (eCameraSync3A_AE | eCameraSync3A_AWB))
        {
            for (i = 1; i < pGroup->nChNum; i++)
            {
                pMember = g_tIspMidHandler.pChData[pGroup->anCh[i]];
                if (pMember && (pMember->nFlagCus3A & 0x1A))
                {
                    CameraIsp_ConfigFrameEvent(pGroup->anCh[i], nBypass);
                    CameraIsp_TriggerFrameEvent(pGroup->anCh[i], 0);
                }
            }
        }
        CameraIsp_TriggerFrameEvent(nMasterCh, 0);
    }

    if (!(pMaster->nFlagCus3A & 0x2))
    {
        CameraIspAlgo_IQProcFrame(nMasterCh, pMaster, 0, 0);
        CameraIsp_Sync3AApplyResult(nMasterCh, pMaster, 0);
    }
}

u8 IspMid_IsSync3AApi(IspMidChData_t *pChData, u32 nCtlID)
{
    if (!IspMid_IsSync3AMode(pChData))
        return 0;

    if ((nCtlID == ID_API_ISP_IQ_LSC) || (nCtlID == ID_API_ISP_IQ_ALSC) || (nCtlID == ID_API_ISP_IQ_ALSC_OFFSET) || (nCtlID == ID_API_ISP_IQ_AWBALIGN))
        return 0;

    if ((nCtlID >= ID_API_CALIBRATION_20_BASE) && (nCtlID <= ID_API_CALIBRATION_20_END))
        return 0;

    if ((nCtlID >= ID_API_ISP_IQ_BASE) && (nCtlID <= ID_API_ISP_IQ_END))
        return !!(pChData->nSync3AType & eCameraSync3A_IQ);

    if ((nCtlID >= ID_API_ISP_AE_BASE) && (nCtlID <= ID_API_ISP_AE_END))
        return !!(pChData->nSync3AType & eCameraSync3A_AE);

    if ((nCtlID >= ID_API_ISP_AWB_BASE) && (nCtlID <= ID_API_ISP_AWB_END))
        return !!(pChData->nSync3AType & eCameraSync3A_AWB);

    return 1;
}

IspMidChData_t *IspMid_GetSync3AApiSource(IspMidChData_t *pChData, u32 nCtlID)
{
    IspMidChData_t *pMaster;

    if ((nCtlID < ID_API_ISP_AE_BASE) || (nCtlID > ID_API_ISP_AWB_END) || !IspMid_IsSync3AApi(pChData, nCtlID))
        return NULL;

    pMaster = g_tIspMidHandler.pChData[IspMid_GetSync3AGroup(pChData)->anCh[0]];
    if (!pMaster || !pMaster->bChEnabled || (pMaster == pChData))
        return NULL;

    return pMaster;
}

int CameraGetSync3AInfo(int nCh, u8 bAwb, CusSync3AInfo_t *pInfo)
{
    IspMidChData_t *pChData = ((u32)nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    IspMidSync3AGroup_t *pGroup;
    u32 i;

    memset(pInfo, 0, sizeof(CusSync3AInfo_t));

    if (!IspMid_IsSync3AMode(pChData))
        return 0;

    pGroup = IspMid_GetSync3AGroup(pChData);
    pInfo->nChGroupID = pChData->nSync3AGroupId;
    pInfo->nChSync3AType = pChData->nSync3AType;
    pInfo->nGroupSyncChNum = pGroup->nChNum;
    for (i = 0; i < pGroup->nChNum; i++)
        pInfo->stSync3AChMap[i].nCh = pGroup->anCh[i];
    pInfo->nStatsPostProcessing = bAwb ? pChData->nAwbStatsPostProc : pChData->nAeStatsPostProc;

    return 0;
}

static int CameraSetStatsPostProcessing(int nCh, u8 bAwb, u32 nType)
{
    IspMidChData_t *pChData = ((u32)nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    IspMidChData_t *pMember;
    u32 i;

    if (!pChData || (nType > 1))
    {
        ISPMID_ERR("%s, ch:%u type:%u\n", __FUNCTION__, nCh, nType);
        return -1;
    }

    for (i = 0; i < 32; i++)
    {
        pMember = g_tIspMidHandler.pChData[i];
        if (!pMember || ((pMember != pChData) && (!IspMid_IsSync3AMode(pChData) || (pMember->nSync3AGroupId != pChData->nSync3AGroupId))))
            continue;

        if (bAwb)
            pMember->nAwbStatsPostProc = nType;
        else
            pMember->nAeStatsPostProc = nType;
    }

    return 0;
}

int CameraSetAeSource(int nCh, u8 u8Source)
{
    IspMidChData_t *pChData = ((u32)nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    IspMidChData_t *pMember;
    u32 i;

    if (!pChData || (u8Source < AE_SOURCE_FROM_P0_OBC_BF_HDR) || (u8Source > AE_SOURCE_FROM_P1_WBG_BF_HDR))
    {
        ISPMID_ERR("%s, ch:%u source:%u\n", __FUNCTION__, nCh, u8Source);
        return -1;
    }

    for (i = 0; i < 32; i++)
    {
        pMember = g_tIspMidHandler.pChData[i];
        if (!pMember)
            continue;
        if ((pMember != pChData) && (!IspMid_IsSync3AMode(pChData) || !(pChData->nSync3AType & eCameraSync3A_AE) || (pMember->nSync3AGroupId != pChData->nSync3AGroupId)))
            continue;

        g_au8AeSource[i] = u8Source;
        pMember->tIspAttr.u8AeSource = u8Source;
        memset(&pMember->tIspAttr.tAeWinCropMax, 0, sizeof(RECT_t));

        if (!IspMid_IsFrameMode(pMember->eRunningMode))
            CameraIspAlgo_3A_StatisticInit(pMember, &pMember->tIspAttr);
    }

    return 0;
}

int CameraGetAeSource(int nCh, u8 *pu8Source)
{
    IspMidChData_t *pChData = ((u32)nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;

    if (!pChData || !pu8Source)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (g_au8AeSource[nCh])
        *pu8Source = g_au8AeSource[nCh];
    else
        *pu8Source = IspMid_IsEnableHdrPipe(pChData->eRunningMode) ? AE_SOURCE_FROM_P1_WBG_BF_HDR : AE_SOURCE_FROM_P0_WBG_AF_HDR;

    return 0;
}

int CameraSetAeStatsPostProcessing(int nCh, u32 nType)
{
    return CameraSetStatsPostProcessing(nCh, 0, nType);
}

int CameraSetAwbStatsPostProcessing(int nCh, u32 nType)
{
    return CameraSetStatsPostProcessing(nCh, 1, nType);
}

static void CameraIspAlgo_BackupHdrAwbHistoStatistic(IspMidChData_t *pChData)
{
    IspAllStats_t *ptStats = &pChData->tRefStatisticsBuf;
    void **ppAwb[2] = {&ptStats->pAWB, &ptStats->pAWB_short_frame};
    void **ppHisto[2] = {&ptStats->pHisto0, &ptStats->pHisto0_Short_Frame};
    u32 nAwbShort = (pChData->nHdrAwbSrcSel != AWB_SOURCE_P1_OBC_BF_HDR);
    u32 nHistoShort = (pChData->nHdrHistoSrcSel != HISTO_SOURCE_FROM_P1_WBG_BF_HDR);

    if (!IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        return;

    if (pChData->pHdrAwbStats[!nAwbShort])
        *ppAwb[!nAwbShort] = pChData->pHdrAwbStats[!nAwbShort];
    if (pChData->pHdrHistoStats[!nHistoShort])
        *ppHisto[!nHistoShort] = pChData->pHdrHistoStats[!nHistoShort];

    pChData->pHdrAwbStats[nAwbShort] = *ppAwb[nAwbShort];
    pChData->pHdrHistoStats[nHistoShort] = *ppHisto[nHistoShort];
}

void FrameDoneProcFrameMode(IspMidChData_t *pChData, u32 nParam)
{
    ProcFrameInfo_t tFrameInfo;
    ISP_DRV_HANDLE hIsp;
    u32 u32Do3aEnable = 0;
    u8 bSync3AReady;
    int nFenceDiff;

    hIsp = DrvIsp_GetHandle();
    if (!hIsp)
    {
        ISPMID_ERR("%s, line:%d\n", __FUNCTION__, 4910);
        return;
    }

    g_tIspMidHandler.nFrameDoneProcFrameModeCounter++;

    nFenceDiff = (u16)g_tIspMidHandler.nFDLastRdmaFenceID - DrvIsp_GetRdmaFenceID(hIsp, ISP_DMA_PIPE0);
    if ((nFenceDiff >= 0) && (nFenceDiff < 32))
        return;

    while (1)
    {
        if (IspFrameCtxtRingBufPop(g_tIspMidHandler.hProcFrameQueue, &tFrameInfo) < 0)
            return;

        {
            u32 nFrameSerialCh = tFrameInfo.nCh;
            u8 nVifCh;
            IspMidChData_t *pFrameChData = g_tIspMidHandler.pChData[nFrameSerialCh];
            u32 u32SensorExist;
            u64 nNearestFrameID, nMinmumFrameID;
            IspMidWorkResult_e eResult;

            g_tIspMidHandler.nFDLastRdmaFenceID = tFrameInfo.nFenceID;

            if (!pFrameChData || !pFrameChData->bChEnabled || (pFrameChData->nOpenSeq != tFrameInfo.nOpenSeq))
            {
                ISPMID_DBG("%s, ch:%d drop a frame of an earlier open\n", __FUNCTION__, nFrameSerialCh);
                if (DrvIsp_GetRdmaFenceID(hIsp, ISP_DMA_PIPE0) <= (u16)g_tIspMidHandler.nFDLastRdmaFenceID)
                    return;
                continue;
            }

            u32SensorExist = IspMid_IsSensorBindExist(pFrameChData->nSensorID);
            if (u32SensorExist)
            {
                nVifCh = CameraIsp_GetVifChBySensorId(pFrameChData->nSensorID);
            }

            ISPMID_INFO("[%s]nCh: %d, nParam: 0x%x\n", __FUNCTION__, nFrameSerialCh, nParam);

            if ((pFrameChData->nCtrlFlag & 0xC) && (pFrameChData->IqNE0.dummy2 != 0xDB))
            {
                if (tFrameInfo.nMloadBufID >= 0)
                {
                    IspMLoadFreeFrame(pFrameChData->hMload, tFrameInfo.nMloadBufID);
                }
            }

            pFrameChData->nFrameCount++;
            pFrameChData->u32FrameEndTime = CameraGetCurTime(CAM_OS_TIME_DIFF_MS);
            pFrameChData->u32SwProcTime = (pFrameChData->u32FrameEndTime > pFrameChData->u32CurTime) ? (pFrameChData->u32FrameEndTime - pFrameChData->u32CurTime) : 0;
            pFrameChData->u32RdmaFenceId = tFrameInfo.nFenceID;
            pFrameChData->u32HwProcTime = nParam >> 20;
            pFrameChData->u64FDProcFrameID = tFrameInfo.nFrameID;

            if (tFrameInfo.nFrameID > pFrameChData->u64CtxProcFrameID)
            {
                ISPMID_INFO("\n[ds]Ch=%d, FrameInfo.FrameId=%lld, u32CtxProcFrameId=%lld", tFrameInfo.nCh, tFrameInfo.nFrameID, pFrameChData->u64CtxProcFrameID);
            }
            else
            {
                CameraIspAlgo_WdrStitchLpf(nFrameSerialCh, pFrameChData);

                bSync3AReady = 0;
                if (tFrameInfo.tStatsBufInfo.pAE0)
                {
                    pFrameChData->nHdrAwbSrcSel = tFrameInfo.nAwbSrcSel;
                    pFrameChData->nHdrHistoSrcSel = tFrameInfo.nHistoSrcSel;

                    if (IspMid_IsSync3AMode(pFrameChData))
                        bSync3AReady = CameraIsp_Sync3ACollectStats(nFrameSerialCh, pFrameChData, &tFrameInfo.tStatsBufInfo);
                    else
                    {
                        pFrameChData->tRefStatisticsBuf = tFrameInfo.tStatsBufInfo;
                        CameraIspAlgo_BackupHdrAwbHistoStatistic(pFrameChData);
                    }
                }

                pFrameChData->tDbgInfo.nCount++;

                DrvIsp_HDRReadDynamicAlign(hIsp, 0, pFrameChData->IqHDR.nalignGain);

                if ((pFrameChData->nCtrlFlag & 0x1) && pFrameChData->tRefStatisticsBuf.pNE)
                {
                    DrvIsp_DNRReadIQNoiseEst(hIsp, 0, (u16 *)&pFrameChData->IqNE0, pFrameChData->tRefStatisticsBuf.pNE);
                }

                if (pFrameChData->nCtrlFlag & 0x10)
                {
                    nNearestFrameID = pFrameChData->nFrameCount;
                    nMinmumFrameID = (nNearestFrameID > 16) ? (nNearestFrameID - 16) : 1;
                    while (nNearestFrameID)
                    {
                        eResult = IspMidWorkExecute(&pFrameChData->tIspMidWorkQ, nNearestFrameID, ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, 1);
                        if (eResult == ISPMID_WORK_OK)
                            break;
                        nNearestFrameID--;
                        if (nNearestFrameID < nMinmumFrameID)
                            break;
                    }
                }

                pFrameChData->nCurSensorFID = DrvVif_GetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pFrameChData));

                if (!(g_nIspSkipFuncFlag & 0x2) && IspMid_IsSync3AMode(pFrameChData))
                {
                    if (bSync3AReady)
                        CameraIsp_Sync3AProcFrame(pFrameChData);
                }
                else if (!(g_nIspSkipFuncFlag & 0x2))
                {
                    u32Do3aEnable = 0;
                    if (pFrameChData->nCurSensorFID != pFrameChData->nLast3ASensorFID)
                    {
                        u32Do3aEnable = 1;
                    }
                    else if (pFrameChData->nCurSensorFID == 0)
                    {
                        u32Do3aEnable = 1;
                    }

                    if ((pFrameChData->nCtrlFlag & 0x70) && (pFrameChData->nFlagCus3A & 0x1A))
                    {
                        CameraIsp_TriggerFrameEvent(nFrameSerialCh, 0);
                    }

                    if (u32Do3aEnable && !(pFrameChData->nFlagCus3A & 0x2))
                    {
                        CameraIspAlgo_IQProcFrame(nFrameSerialCh, pFrameChData, 0, 0);
                    }
                }
            }

            if (pFrameChData->hHwStatisticsBufPoolHandler)
            {
                if (BufPoolPut(pFrameChData->hHwStatisticsBufPoolHandler, tFrameInfo.hStatisBuf) == 0)
                    pFrameChData->tDbgInfo.nStatistBufPutCnt++;
            }

            if (DrvIsp_GetRdmaFenceID(hIsp, ISP_DMA_PIPE0) <= (u16)pFrameChData->u32RdmaFenceId)
                break;
        }
    }
}

static inline void FrameDoneProcRealTimeMode(IspMidChData_t *pChData, u32 nSerialCh)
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
    if (nSerialCh < 32)
    {
        pChData = ptIspMidHandler->pChData[nSerialCh];
        if (!pChData)
        {
            ISPMID_ERR("[%s] pChData is NULL: %d\n", __FUNCTION__, nSerialCh);
        }
        else if (pChData->bChEnabled)
        {
            if (IspMid_IsFrameMode(pChData->eRunningMode))
            {
                FrameDoneProcFrameMode(pChData, (u32)pParam);
            }
            else
            {
                if (!(g_nIspSkipFuncFlag & 0x2))
                    FrameDoneProcRealTimeMode(pChData, nSerialCh);
            }
        }
    }

    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);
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
    IspMidWorkResult_e eRetValSensor, eRetVal3A;

    CamOsMutexLock(&ptIspMidHandler->tGlobalLock);

    nSerialCh = ptIspMidHandler->nCurSerialCh;
    if (nSerialCh >= 32)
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

    if (IspLogGetEn() & ISP_LOG_ISR)
        IspLogPrintTimeStamp("FS_P+");

    pChData->nFrameCount++;

    if (pChData->nFrameCount < 4)
        goto FrameStartProc_End;

    bSkipFrameEn = (g_nIspSkipFuncFlag & 0x2) ? 1 : 0;
    if (bSkipFrameEn)
        goto FrameStartProc_End;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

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
        eRetValSensor = IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 0);
        if (!pChData->bChEnabled)
            goto FrameStartProc_End;
    }

    eRetVal3A = IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_3A, 0);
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

    if ((pChData->nCtrlFlag & 0x1) && pChData->tRefStatisticsBuf.pNE)
    {
        DrvIsp_DNRReadIQNoiseEst(hIsp, 0, (u16 *)&pChData->IqNE0, pChData->tRefStatisticsBuf.pNE);
        if (!pChData->bChEnabled)
            goto FrameStartProc_End;
    }

    if ((pChData->nCtrlFlag & 0x70) && (pChData->nFlagCus3A & 0x1A))
    {
        CameraIsp_TriggerFrameEvent(g_tIspMidHandler.nCurSerialCh, 0);
    }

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

    if ((pChData->nCtrlFlag & 0x3) && (pChData->IqNE0.dummy2 != 0xDB))
    {
        CameraIsp_AddDGainWorkQueue(nSerialCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uIspGainFrmCntDiff);
        if (!pChData->bChEnabled)
            goto FrameStartProc_End;

        if (pChData->nFlagCus3A & 0xA)
        {
            if (pChData->nFrameCount)
            {
                CameraIsp_AddIqShadowWorkQueue(nSerialCh, pChData, pChData->nFrameCount - 1, pChData->tIsp_3A_FrameCnt.uApplyIQFrmCntDiff, eCameraIqGroup0_FS);
                if (!pChData->bChEnabled)
                    goto FrameStartProc_End;
            }
        }
        else
        {
            CameraIsp_AddIqShadowWorkQueue(nSerialCh, pChData, pChData->nFrameCount, pChData->tIsp_3A_FrameCnt.uApplyIQFrmCntDiff, eCameraIqGroup0_FS);
            if (!pChData->bChEnabled)
                goto FrameStartProc_End;
        }
    }

    if ((pChData->nCtrlFlag & 0x10) && !(pChData->nFlagCus3A & 0x2))
    {
        eRetValSensor = IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 1);
        CameraIsp_SensorAeNotify(nVifCh, pChData, SENSOR_FRAME_ACTIVE);
        if (!pChData->bChEnabled)
            goto FrameStartProc_End;
    }

    eRetVal3A = IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_3A, 0);

    _CameraIsp_ApplyIQ(ptIspMidHandler, nSerialCh, eCameraIqGroup0_FE, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);

    if (g_nIspSkipFuncFlag & 0x200)
    {
        DrvIsp_ApplyIspBypassMode(hIsp);
        IspMidApplyDGainMode(1);
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode) && pChData->bMotionOff && (pChData->nFrameCount >= 4))
    {
        DrvIsp_MotionEngineInit(hIsp, &pChData->stMotionAttr);
        pChData->bMotionOff = 0;
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode) && ptIspMidHandler->nCmdQBufMode)
    {
        CameraIsp_MaskIspInput(pChData->eRunningMode, CameraIsp_VifCh2IspPipe(nVifCh, pChData), 0);
        CameraIspCmdqBuffer_FinishBufferWrite(pChData);
    }

FrameStartProc_End:
    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);

    if (IspLogGetEn() & ISP_LOG_ISR)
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
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    u64 nNearestFrameID, nMinmumFrameID;
    u32 u32SensorExist;
    u8 nVifCh;
    u32 u32Cur_Frame_Cnt;
    IspMidWorkResult_e eResult;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;

    nMetaInfo &= 0xFFFFFFFFFFFFULL;

    ISPMID_INFO("[%s][F:%d, %d][nCmdQBufMode: %d][pCurMhalCmdQ: %p]\n", __FUNCTION__, g_tIspMidHandler.nRdmaFenceID, (u32)nMetaInfo, g_tIspMidHandler.nCmdQBufMode, g_tIspMidHandler.pCurMhalCmdQ);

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
            ISPMID_ERR("[C1]Total_FrameDoneIsr=%d, Ch_FrameDoneIsr=%d\n", DrvIsp_GetIrqsCnt(6), DrvIsp_GetFrameDoneIrqsCnt(nSerialCh));
            ISPMID_ERR("[C1]FrameCtxRing=%d, IspThreadWq=%d\n", IspFrameCtxtRingBufStatus(g_tIspMidHandler.hProcFrameQueue), IspDriverThreadWqStatusNumWorks());
            ISPMID_ERR("[C1][---%s---], hStatsBuf NULL handle! nCh = %d, Get=%d, Put=%d\n", __FUNCTION__, nSerialCh, pChData->tDbgInfo.nStatistBufGetCnt, pChData->tDbgInfo.nStatistBufPutCnt);
            ISPMID_ERR("[C1]nMetaInfo=%lld, ChData-FDProcId=%lld\n", nMetaInfo, pChData->u64FDProcFrameID);
            ISPMID_ERR("[C1]FDLastRdmaFenceId=%d, GetRdmaFenceId=%d\n", (u16)g_tIspMidHandler.nFDLastRdmaFenceID, DrvIsp_GetRdmaFenceID(hIsp, ISP_DMA_PIPE0));
            ISPMID_ERR("[C1]Global FrameCount=%d, ChData-FrameCount=%d\n", g_tIspMidHandler.nFrameDoneProcFrameModeCounter, pChData->nFrameCount);
            FrameDoneProcFrameMode(NULL, 0);
            hStatsBuf = BufPoolGet(pChData->hHwStatisticsBufPoolHandler);

            if (!hStatsBuf)
            {
                ISPMID_ERR("Total_FrameDoneIsr=%d, Ch_FrameDoneIsr=%d\n", DrvIsp_GetIrqsCnt(6), DrvIsp_GetFrameDoneIrqsCnt(nSerialCh));
                ISPMID_ERR("FrameCtxRing=%d, IspThreadWq=%d\n", IspFrameCtxtRingBufStatus(g_tIspMidHandler.hProcFrameQueue), IspDriverThreadWqStatusNumWorks());
                ISPMID_ERR("[---%s---], hStatsBuf NULL handle! nCh = %d, Get=%d, Put=%d\n", __FUNCTION__, nSerialCh, pChData->tDbgInfo.nStatistBufGetCnt, pChData->tDbgInfo.nStatistBufPutCnt);
                ISPMID_ERR("nMetaInfo=%lld, ChData-FDProcId=%lld\n", nMetaInfo, pChData->u64FDProcFrameID);
                ISPMID_ERR("FDLastRdmaFenceId=%d, GetRdmaFenceId=%d\n", (u16)g_tIspMidHandler.nFDLastRdmaFenceID, DrvIsp_GetRdmaFenceID(hIsp, ISP_DMA_PIPE0));
                ISPMID_ERR("Global FrameCount=%d, ChData-FrameCount=%d\n", g_tIspMidHandler.nFrameDoneProcFrameModeCounter, pChData->nFrameCount);
                CamOsPanic("BUG_ON(hStatsBuf == NULL); HW buffer can't be NULL");
            }
        }

        pChData->tDbgInfo.nStatistBufGetCnt++;

        DrvIsp_HWBufferAssign(hIsp, BufGetMiuAddr(hStatsBuf), BufGetVirtAddr(hStatsBuf), BufPoolGetElmSize(pChData->hHwStatisticsBufPoolHandler), 1);

        pChData->hRefStatisticsBufHandler = hStatsBuf;
    }

    memset(&tFrameInfo, 0, sizeof(ProcFrameInfo_t));
    tFrameInfo.nCh = nSerialCh;
    tFrameInfo.nFenceID = g_tIspMidHandler.nRdmaFenceID;
    tFrameInfo.nFrameID = nMetaInfo;
    tFrameInfo.hStatisBuf = hStatsBuf;
    tFrameInfo.nMloadBufID = -1;
    tFrameInfo.nOpenSeq = pChData->nOpenSeq;

    if (hStatsBuf)
    {
        DrvIsp_GetStatisBufInfo(hIsp, &tFrameInfo.tStatsBufInfo);
        if (tFrameInfo.tStatsBufInfo.pAE0)
        {
            g_tIspMidHandler.tMemAlloc.flush_cache(tFrameInfo.tStatsBufInfo.pAE0, DrvIsp_HWBufferAllocSize());
        }
    }

    if ((pChData->nCtrlFlag & 0xC) && (pChData->IqNE0.dummy2 != 0xDB))
    {
        tFrameInfo.nMloadBufID = IspMLoadNextFrame(pChData->hMload);
        if (tFrameInfo.nMloadBufID < 0)
        {
            ISPMID_ERR("%s, line:%d\n", __FUNCTION__, 5860);
        }
    }

    if (tFrameInfo.nFrameID < pChData->u64CtxProcFrameID)
    {
        IspMidWorkFlush(&pChData->tIspMidWorkQ);
        ISPMID_DBG("[%d] LastMeta: %lld, CurMeta: %lld\n", nSerialCh, pChData->u64CtxProcFrameID, tFrameInfo.nFrameID);
    }

    u32SensorExist = IspMid_IsSensorBindExist(pChData->nSensorID);
    if (u32SensorExist)
    {
        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);
    }

    pChData->u64CurVifFrameCnt = DrvVif_GetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));

    pChData->u64CtxProcFrameID = tFrameInfo.nFrameID;
    CameraIsp_UpdateFPS(pChData);

    if (!g_tIspMidHandler.nCmdQBufMode && pCmdqIF)
    {
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        if (CameraIspCmdqBuffer_GetNextWrBufPtr(pChData) == -1)
        {
            ISPMID_ERR("Isp cmdq get next write buffer pointer failed\n");
        }
    }

    Camera3DNR_Init(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pChData->n3DnrLevel);
    Camera3DNR_Enable(pChData->n3DnrLevel);

    if (!IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData))
    {
        DrvIsp_SetWdrClk(hIsp, 1);
        CameraIspAlgo_WDR_Init(pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);
    }
    else
    {
        DrvIsp_SetWdrClk(hIsp, 0);
    }

    if (pChData->tIspAttr.nIspSimpleBayerMode)
    {
        if (g_tIspMidHandler.nIspApplySimpleBayerMechanism)
        {
            if (g_tIspMidHandler.nIspApplySimpleBayerMechanism == 32)
                CamOsPrintf("[%s] SimpleBayerMode 3A_IQ_Dgain Apply......\n", __FUNCTION__);

            IspMidApplyDGainMode(1);
            CameraIspAlgo_3A_IQ_Config(nSerialCh, pChData, &pChData->tIspAttr);
            if (g_tIspMidHandler.nIspApplySimpleBayerMechanism <= 32)
                g_tIspMidHandler.nIspApplySimpleBayerMechanism--;
        }
    }
    else
    {
        CameraIspAlgo_3A_IQ_Config(nSerialCh, pChData, &pChData->tIspAttr);
    }

    DrvIsp_InOutModeConfig(hIsp, &pChData->tIspAttr);

    DrvIsp_SetDebugFenceID(hIsp, 11, (DrvIsp_RotEngineIsEnable(pChData->tIspAttr.eIspRotType) && (pChData->tDbgInfo.nContextSwitch == 1)) ? 0x5A5A : 0);

    u32Cur_Frame_Cnt = (u32)pChData->nFrameCount % pChData->tIsp_3A_FrameCnt.nISP3AFramePeriodTotal;
    if (((1 << u32Cur_Frame_Cnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAwb) && (pChData->nCtrlFlag & 0x20))
    {
        CameraIspAlgo_AWB_SwitchSourceHdrPipeFrameMode(nSerialCh, pChData);
    }
    if (((1 << u32Cur_Frame_Cnt) & pChData->tIsp_3A_FrameCnt.nISP3AFrameCountDoAe) && (pChData->nCtrlFlag & 0x10))
    {
        CameraIspAlgo_Histo_SwitchSourceHdrPipeFrameMode(nSerialCh, pChData);
    }

    DrvIsp_SetRdmaFenceID(hIsp, ISP_DMA_PIPE1, nSerialCh | 0x8000);

    if (pChData->u32CurFrameCnt < 2)
        DrvIsp_ClrCmdqIrq(hIsp, 0x40);

    pChData->nApplyIQFsResult = -1;
    pChData->nApplyIQFeResult = -1;
    pChData->nApplyDGainResult = -1;

    g_tIspMidHandler.nCurSerialCh = nSerialCh;
    CameraIspCmdqBuffer_IndexMode_Enable(nSerialCh, pChData, 1);

    eResult = ISPMID_WORK_FAIL;
    nNearestFrameID = IspMid_IsSensorBindExist(pChData->nSensorID) ? tFrameInfo.nFrameID : pChData->nFrameCount;
    nMinmumFrameID = (nNearestFrameID > 16) ? (nNearestFrameID - 16) : 1;
    pChData->tDbgInfo.nContextExecID = nNearestFrameID;
    while (nNearestFrameID)
    {
        eResult = IspMidWorkExecute(&pChData->tIspMidWorkQ, nNearestFrameID, ISPMID_WORK_PARAM_TYPE_3A, 1);
        if (eResult == ISPMID_WORK_OK)
            break;
        nNearestFrameID--;
        if (nNearestFrameID < nMinmumFrameID)
            break;
    }

    ISPMID_INFO("[%d]Meta: [%lld][%lld, %lld]\n", nSerialCh, pChData->u64CurVifFrameCnt, tFrameInfo.nFrameID, nNearestFrameID);

    if ((eResult == ISPMID_WORK_FAIL) || pChData->nApplyIQFsResult || pChData->nApplyIQFeResult || pChData->nApplyDGainResult)
    {
        if (pChData->nApplyIQFsResult)
        {
            pChData->u32ApplyIQFsLostCnt++;
            _CameraIsp_ApplyIQ(&g_tIspMidHandler, nSerialCh, eCameraIqGroup0_FS, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
        }

        if (pChData->nApplyIQFeResult)
        {
            pChData->u32ApplyIQFeLostCnt++;
            _CameraIsp_ApplyIQ(&g_tIspMidHandler, nSerialCh, eCameraIqGroup0_FE, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
        }

        if (pChData->nApplyDGainResult)
        {
            CameraIsp_AddDGainWorkQueue(nSerialCh, pChData, 0, 0);
            IspMidWorkExecute(&pChData->tIspMidWorkQ, 0, ISPMID_WORK_PARAM_TYPE_3A, 1);
        }

        ISPMID_INFO("[%d] def IQ(%d,%d), Vif: %lld, Meta: %lld, LastFID: %lld\n", nSerialCh, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index, pChData->u64CurVifFrameCnt, tFrameInfo.nFrameID, nNearestFrameID);

        if (pChData->nCtrlFlag & 0xC)
            eResult = ISPMID_WORK_OK;
    }

    if (g_nIspSkipFuncFlag & 0x200)
    {
        DrvIsp_ApplyIspBypassMode(hIsp);
        IspMidApplyDGainMode(1);
    }

    if ((pChData->tDbgInfo.nContextSwitch == 1) && pChData->n3DnrLevel)
        Camera3DNR_SoftwareResetFor1stFrame(pChData->n3DnrLevel);

    if (!g_tIspMidHandler.nCmdQBufMode && pCmdqIF)
    {
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
        CameraIspCmdqBuffer_FinishBufferWrite(pChData);
    }

    CameraIspCmdqBuffer_IndexMode_Enable(0, pChData, 0);

    if (!g_tIspMidHandler.nCmdQBufMode && (eResult == ISPMID_WORK_OK) && pCmdqIF)
    {
        if ((pChData->nCtrlFlag & 0xC) && (pChData->IqNE0.dummy2 != 0xDB))
        {
            if (pChData->nMloadFireResult == 0)
            {
                CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_MLOAD_DONE);
                DrvIsp_ClrCmdqIrq(hIsp, 0x40);
            }
        }
    }

    g_tIspMidHandler.nCurSerialCh = nSerialCh;

    tFrameInfo.nAwbSrcSel = pChData->eAwbSrcSel;
    tFrameInfo.nHistoSrcSel = pChData->eHistoSrcSel;

    if (IspFrameCtxtRingBufPush(g_tIspMidHandler.hProcFrameQueue, &tFrameInfo) < 0)
    {
        ISPMID_ERR("[ISPMID] Processing frame queue full.\n");
    }

    return 0;
}

int CameraContextSwitchIspPipeBypass(u32 nSerialCh, IspMidChData_t *pChData, u64 nMetaInfo)
{
    ProcFrameInfo_t tFrameInfo;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int iRetVal = 0;
    u32 u32SensorExist;
    u8 nVifCh;

    if (!hIsp)
    {
        ISPMID_ERR("%s, NULL handle!\n", __FUNCTION__);
        return -1;
    }

    memset(&tFrameInfo, 0, sizeof(ProcFrameInfo_t));
    tFrameInfo.nCh = nSerialCh;
    tFrameInfo.nFenceID = g_tIspMidHandler.nRdmaFenceID;
    tFrameInfo.nFrameID = nMetaInfo & 0xFFFFFFFFFFFFULL;

    tFrameInfo.nMloadBufID = -1;
    tFrameInfo.nOpenSeq = pChData->nOpenSeq;

    if (tFrameInfo.nFrameID < pChData->u64CtxProcFrameID)
    {
        IspMidWorkFlush(&pChData->tIspMidWorkQ);
        ISPMID_DBG("[%d] LastMeta: %lld, CurMeta: %lld\n", nSerialCh, pChData->u64CtxProcFrameID, tFrameInfo.nFrameID);
    }

    u32SensorExist = IspMid_IsSensorBindExist(pChData->nSensorID);
    if (u32SensorExist)
    {
        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);
    }

    pChData->u64CurVifFrameCnt = DrvVif_GetSensorFrmCnt64(CameraIsp_GetMappingVifCh(pChData));

    pChData->u64CtxProcFrameID = tFrameInfo.nFrameID;
    CameraIsp_UpdateFPS(pChData);

    Camera3DNR_Init(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pChData->n3DnrLevel);
    Camera3DNR_Enable(pChData->n3DnrLevel);

    DrvIsp_SetWdrClk(hIsp, 0);

    DrvIsp_InOutModeConfig(hIsp, &pChData->tIspAttr);

    iRetVal = DrvIsp_ApplyIspBypassMode(hIsp);

    g_tIspMidHandler.nCurSerialCh = nSerialCh;

    if (IspFrameCtxtRingBufPush(g_tIspMidHandler.hProcFrameQueue, &tFrameInfo) < 0)
    {
        ISPMID_ERR("[ISPMID] Processing frame queue full.\n");
    }

    return iRetVal;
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

        if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && !(pChData->nCtrlFlag & 0xA))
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

static s32 CameraMemAlloc(u32 nDevId, u8 *pu8Name, u32 nSize, u64 *pPtr)
{
    CamOsRet_e eRet;
    void *_pVirtPtr;
    void *_pPhysPtr;
    void *_pMiuPtr;

    eRet = CamOsDirectMemAlloc((const char *)pu8Name, nSize, &_pVirtPtr, &_pPhysPtr, &_pMiuPtr);

    *pPtr = (u32)_pMiuPtr;

    return (eRet == CAM_OS_OK) ? 0 : -1;
}

static s32 CameraMemFree(u32 nDevId, u64 u64MiuAddr)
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

static inline void CameraMemUnmap(void *pVirtAddr)
{
}

static s32 CameraFlushCache(void *pVirtAddr, u32 u32Size)
{
    CamOsMemInvalidate(pVirtAddr, u32Size);

    return 0;
}

int CameraAllocDmaBuffer(u32 nDevId, void *ptMemAlloc, char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pVirtAddr, u32 *pMiuAddr, u8 bCache)
{
    u64 nMiuAddr = 0;
    u32 nVirt;
    s32 ret;

    ret = g_tIspMidHandler.tMemAlloc.alloc(nDevId, (u8 *)pName, nReqSize, &nMiuAddr);

    if (ret)
    {
        ISPMID_ERR("[ISP] Failed to allocate physical memory, req size = 0x%X, err code = 0x%X\n", nReqSize, ret);
        return -1;
    }

    nVirt = (u32)g_tIspMidHandler.tMemAlloc.map(nMiuAddr, nReqSize, bCache);

    if (!nVirt)
    {
        ISPMID_ERR("[%s] Alloc [%s] fail to map Virt=0 from Miu=0x%llx", __FUNCTION__, pName, nMiuAddr);
        return -1;
    }

    *pVirtAddr = nVirt;
    *pMiuAddr = (u32)nMiuAddr;
    *pPhysAddr = ptMemAlloc ? (u32)nMiuAddr : (u32)CamOsDirectMemMiuToPhys((void *)(u32)nMiuAddr);

    ISPMID_DBG("[%s]Sz=0x%x , Vir=0x%x, Miu=0x%x, Phys=0x%x, C=%d, L_Miu=0x%x, L_Virt=0x%x ==\n", pName, nReqSize, *pVirtAddr, *pMiuAddr, *pPhysAddr, bCache, (u32)nMiuAddr, nVirt);

    return ret;
}

int CameraFreeDmaBuffer(u32 nDevId, u32 nMiuAddr, u32 nVirt, u32 nBufSize)
{
    g_tIspMidHandler.tMemAlloc.flush_cache((void *)nVirt, nBufSize);
    g_tIspMidHandler.tMemAlloc.unmap((void *)nVirt);
    g_tIspMidHandler.tMemAlloc.free(nDevId, nMiuAddr);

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


int CameraIsp_InitChannelFmt(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    u32 u32InitCtrlFlag;

    if (!pOpenAttr || !pChData)
        return -1;

    pChData->nFrameCount = 0;

    pChData->tDbgInfo.nCount = 0;
    pChData->tDbgInfo.nContextSwitch = 0;

    if (g_tIspMidHandler.nCtrlFlag[pOpenAttr->nSerialCh] & 0x80000000)
    {
        g_tIspMidHandler.nCtrlFlag[pOpenAttr->nSerialCh] &= ~0x80000000;
        u32InitCtrlFlag = g_tIspMidHandler.nCtrlFlag[pOpenAttr->nSerialCh];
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

    if ((pOpenAttr->ePixelFmt == eCameraPixelFormat_YUYV) || (pOpenAttr->ePixelFmt == eCameraPixelFormat_NV12))
        pChData->nCtrlFlag = 0xA;

    if (!pChData->tSrInfo.nAEShutterDelay)
        pChData->nCtrlFlag &= ~0x10;

    if (!IspMid_IsSensorBindExist(pChData->nSensorID))
        pChData->nCtrlFlag &= ~0x70;

    pChData->eRunningMode = pOpenAttr->eMode;
    pChData->n3DnrLevel = pOpenAttr->n3DNRLevel;

    pChData->tSrInfo.nWidth = pOpenAttr->nCropWidth;
    pChData->tSrInfo.nHeight = pOpenAttr->nCropHeight;

    pChData->tSrInfo.nMaxFps = 30;
    pChData->tSrInfo.nMinFps = 5;

    {
        SensorBayerID_e _eIspOpenAttrBayerIdToSensorBayerId[] =
        {
            SENSOR_BAYER_RG,
            SENSOR_BAYER_GR,
            SENSOR_BAYER_BG,
            SENSOR_BAYER_GB,
            SENSOR_BAYER_BG,
            SENSOR_BAYER_GB,
            SENSOR_BAYER_BG,
            SENSOR_BAYER_GB,
            SENSOR_BAYER_GR,
            SENSOR_BAYER_RG,
            SENSOR_BAYER_GR,
            SENSOR_BAYER_RG,
        };

        pChData->tSrInfo.eBayerID = (pOpenAttr->eBayerID == eCamerBayerID_Invalid) ? SENSOR_BAYER_RG : _eIspOpenAttrBayerIdToSensorBayerId[pOpenAttr->eBayerID];
    }

    switch (pOpenAttr->ePixelFmt)
    {
    case eCameraPixelFormat_Bayer8BPP:
        pChData->tSrInfo.eDataPrec = SENSOR_FMT_RGB_BAYER8;
        break;
    case eCameraPixelFormat_Bayer10BPP:
        pChData->tSrInfo.eDataPrec = SENSOR_FMT_RGB_BAYER10;
        break;
    case eCameraPixelFormat_Bayer12BPP:
    case eCameraPixelFormat_BayerFbc12:
        pChData->tSrInfo.eDataPrec = SENSOR_FMT_RGB_BAYER12;
        break;
    case eCameraPixelFormat_Bayer16BPP:
        pChData->tSrInfo.eDataPrec = SENSOR_FMT_RGB_BAYER16;
        break;
    default:
        break;
    }

    if (pOpenAttr->nEnIspHdrIMI && !IspMid_IsFrameMode(pOpenAttr->eMode)
        && IspMid_IsEnableHdrPipe(pOpenAttr->eMode) && !pOpenAttr->n3DNRLevel)
    {
        pChData->nEnIspHdrIMI = 1;
    }
    else
    {
        pChData->nEnIspHdrIMI = 0;

        if (pOpenAttr->nEnIspHdrIMI)
            pOpenAttr->nHdrBufAddrByMI = 0;
    }

    if (g_nIspSkipFuncFlag & 0x40)
        pChData->nEnIspHdrIMI = 0;

    ISPMID_DBG("ChData IMI: %d\n", pChData->nEnIspHdrIMI);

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

    ptIspAttr->u8AeSource = g_au8AeSource[pOpenAttr->nSerialCh];

    if (!IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL)
        && ((g_nIspSkipFuncFlag & 0x10)
            || !IspMid_IsSensorBindExist(pChData->nSensorID)
            || (IspMid_IsSensorBindExist(pChData->nSensorID) && !DrvVif_GetSensorInputFmt(CameraIsp_GetVifChBySensorId(pChData->nSensorID)))
            || !DrvVif_GetWdmaInputFmt(CameraIsp_GetMappingVifCh(pChData))
            || !IspMid_IsSensorBindExist(pChData->nSensorID)))
    {
        CamOsPrintf("\n--- Isp nIspSimpleBayerMode ---");
        pChData->nCtrlFlag &= ~0x70;

        pChData->nFlagCus3A &= ~0x1A;
        g_tIspMidHandler.nFlagCus3A[pOpenAttr->nSerialCh] &= ~0x1A;

        if (g_nIspSkipFuncFlag & 0x2000)
        {
            ptIspAttr->nIspSimpleBayerMode = 0;

            pChData->nCtrlFlag |= 0x20;
            pChData->nFlagCus3A |= 0x8;
            g_tIspMidHandler.nFlagCus3A[pOpenAttr->nSerialCh] |= 0x8;

            CamOsPrintf("\n--- Isp nIspSimpleBayerMode [Force_Normal_Bayer] ---");
        }
        else
        {
            ptIspAttr->nIspSimpleBayerMode = 1;
        }
    }
    else
    {
        CamOsPrintf("\n--- Isp nIspSimpleBayerMode_OFF YUV=%d ---", IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL));
        if (IspMid_IsSensorBindExist(pChData->nSensorID))
            CamOsPrintf("\n=== SensorInputFmt=%d", DrvVif_GetSensorInputFmt(CameraIsp_GetVifChBySensorId(pChData->nSensorID)));
        CamOsPrintf("\n=== MappingVifCh=%d, WdmaInputFmt=%d", CameraIsp_GetMappingVifCh(pChData), DrvVif_GetWdmaInputFmt(CameraIsp_GetMappingVifCh(pChData)));
    }

    if (g_tIspMidHandler.nIspApplySimpleBayerMechanism != 33)
    {
        g_tIspMidHandler.nIspApplySimpleBayerMechanism = ptIspAttr->nIspSimpleBayerMode ? 32 : 33;
    }

    if (ptIspAttr->nIspSimpleBayerMode && IspMid_IsSensorBindExist(pChData->nSensorID))
        ptIspAttr->bAeEnable = 1;
    else
        ptIspAttr->bAeEnable = (pChData->nCtrlFlag >> 4) & 0x1;

    ptIspAttr->bAwbEnable = (pChData->nCtrlFlag >> 5) & 0x1;

    memcpy(&pChData->tIspAttr, ptIspAttr, sizeof(IspInOutAttr_t));

    return 0;
}

int CameraIsp_HdrPipeAllocateBuffer(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    u32 nPhysAddr = 0;
    u32 nVirtAddr = 0;
    u32 nMiuAddr = 0;
    int nReqSize;

    if (!pOpenAttr || !pChData || !ptIspAttr)
        return -1;

    if (((nPipe == 0) && !IspMid_IsFrameMode(pOpenAttr->eMode) && IspMid_IsEnableHdrPipe(pOpenAttr->eMode))
        || ((g_nIspSkipFuncFlag & 0x400) && IspMid_IsFrameMode(pOpenAttr->eMode) && !g_tIspMidHandler.tP1Buf.nMiuAddr))
    {
        if (g_nIspSkipFuncFlag & 0x400)
            ptIspAttr->eIspDataPrecision = ISP_DATAPRECISION_16;

        switch (ptIspAttr->eIspDataPrecision)
        {
        case ISP_DATAPRECISION_16:
            nReqSize = (((ptIspAttr->tCrop.w + 7) >> 3) * ptIspAttr->tCrop.h) << 4;
            break;
        case ISP_DATAPRECISION_8:
        case ISP_DATAPRECISION_10:
        case ISP_DATAPRECISION_12:
            nReqSize = ((ptIspAttr->tCrop.w + 15) & ~15) * ptIspAttr->tCrop.h;
            break;
        default:
            ISPMID_ERR("[%s] data precision error!! fmt: %d\n", __FUNCTION__, ptIspAttr->eIspDataPrecision);
            return -1;
        }

        g_tIspMidHandler.tP1Buf.nPitch = (u32)nReqSize / ptIspAttr->tCrop.h;

        if (!(g_nIspSkipFuncFlag & 0x400))
            nReqSize = nReqSize >> 3;

        g_tIspMidHandler.tP1Buf.nWidth = ptIspAttr->tCrop.w;
        g_tIspMidHandler.tP1Buf.nHeight = ptIspAttr->tCrop.h;

        if (pChData->nEnIspHdrIMI)
        {
            if (DrvIsp_IMI_ReservedSize() && !DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType) && (g_tIspMidHandler.tP1Buf.nWidth <= DrvIsp_IMI_GetWidthLimit()))
            {
                g_tIspMidHandler.tP1Buf.nBufSize = DrvIsp_IMI_ReservedSize();

                ISPMID_DBG("[IMI] BufSize = %ld\n", pOpenAttr->nHdrBufAddrByMI ? g_tIspMidHandler.tP1Buf.nBufSize : nReqSize);
            }
            else
            {
                pChData->nEnIspHdrIMI = 0;
                pOpenAttr->nHdrBufAddrByMI = 0;
            }
        }

        if (pOpenAttr->nHdrBufAddrByMI)
        {
            g_tIspMidHandler.tP1Buf.nVirt = 0;
            g_tIspMidHandler.tP1Buf.nPhysAddr = pOpenAttr->nHdrBufAddrByMI;
            g_tIspMidHandler.tP1Buf.nMiuAddr = pOpenAttr->nHdrBufAddrByMI;
        }
        else
        {
            if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, "HDR_BUF", nReqSize, &nPhysAddr, &nVirtAddr, &nMiuAddr, 0) == 0)
            {
                g_tIspMidHandler.tP1Buf.nVirt = nVirtAddr;
                g_tIspMidHandler.tP1Buf.nPhysAddr = nPhysAddr;
                g_tIspMidHandler.tP1Buf.nMiuAddr = nMiuAddr;
                g_tIspMidHandler.tP1Buf.nBufSize = nReqSize;

                if (g_nIspSkipFuncFlag & 0x400)
                {
                    memset((void *)nVirtAddr, 0, nReqSize);
                }
            }
            else
            {
                memset(&g_tIspMidHandler.tP1Buf, 0, sizeof(FrameBufferInfo_t));
                ISPMID_ERR("[%s] Fail to allocate HDR buffer!!!!!\n", __FUNCTION__);
                return -1;
            }
        }

        ISPMID_INFO("[%s] BufSize = 0x%x, Addr = 0x%x\n", __FUNCTION__, nReqSize, g_tIspMidHandler.tP1Buf.nMiuAddr);
    }

    return 0;
}

inline int CameraIsp_HdrPipeReleaseBuffer(u32 nPipe, IspMidChData_t *pChData)
{
    if ((nPipe == 0) && !IspMid_IsFrameMode(pChData->eRunningMode) && IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        if (g_tIspMidHandler.tP1Buf.nMiuAddr && g_tIspMidHandler.tP1Buf.nVirt)
        {
            CameraFreeDmaBuffer(pChData->nDevId, g_tIspMidHandler.tP1Buf.nMiuAddr, g_tIspMidHandler.tP1Buf.nVirt, g_tIspMidHandler.tP1Buf.nBufSize);
        }
        memset(&g_tIspMidHandler.tP1Buf, 0, sizeof(FrameBufferInfo_t));
    }

    return 0;
}

int CameraIsp_HdrPipeInit(u32 nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pOpenAttr || !pChData || !ptIspAttr)
        return -1;

    if ((nPipe == 0) && !IspMid_IsFrameMode(pOpenAttr->eMode))
    {
        if (IspMid_IsEnableHdrPipe(pOpenAttr->eMode))
        {
            if ((g_tIspMidHandler.tP1Buf.nWidth < ptIspAttr->tCrop.w) || (g_tIspMidHandler.tP1Buf.nHeight < ptIspAttr->tCrop.h))
            {
                ISPMID_DBG("%s,line:%d error!", __FUNCTION__, 6953);
                return -1;
            }

            ISPMID_INFO("HDR_P1 (w,h) = (%d, %d), Depth = %d\n", g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight, ptIspAttr->eIspDataPrecision);

            DrvIsp_DMA_DoubleBuffEnable(hIsp, 0, 0);
            DrvIsp_DMA_WdmaFifoConfig(hIsp, 1);

            {
                CameraRawStoreCfg_t tRawStoreCfg;

                memset(&tRawStoreCfg, 0, sizeof(CameraRawStoreCfg_t));

                switch (ptIspAttr->eIspDataPrecision)
                {
                case ISP_DATAPRECISION_8:
                    ISPMID_INFO("HDR 8-bits\n");
                    break;
                case ISP_DATAPRECISION_10:
                    tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
                    ISPMID_INFO("HDR 10-bits\n");
                    break;
                case ISP_DATAPRECISION_12:
                    tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                    ISPMID_INFO("HDR 12-bits\n");
                    break;
                default:
                    ISPMID_ERR("[%s] data precision error!! fmt: %d\n", __FUNCTION__, ptIspAttr->eIspDataPrecision);
                case ISP_DATAPRECISION_16:
                    tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                    ISPMID_INFO("HDR 16-bits\n");
                    break;
                case ISP_DATAPRECISION_FBC_12:
                    tRawStoreCfg.ePixelFmt = eCameraPixelFormat_BayerFbc12;
                    ISPMID_INFO("HDR FBC12\n");
                    break;
                }

                tRawStoreCfg.eIspDataPrecision = ptIspAttr->eIspDataPrecision;
                tRawStoreCfg.eBayerID = (CameraBayerID_e)ptIspAttr->eSnrBayerID;
                tRawStoreCfg.nWidth = g_tIspMidHandler.tP1Buf.nWidth;
                tRawStoreCfg.nHeight = g_tIspMidHandler.tP1Buf.nHeight;
                tRawStoreCfg.nPitch[0] = g_tIspMidHandler.tP1Buf.nPitch;
                tRawStoreCfg.nPhysAddr[0] = g_tIspMidHandler.tP1Buf.nMiuAddr;
                tRawStoreCfg.nIsRawStoreAutoMode = 1;
                tRawStoreCfg.nIsRawStoreRingMode = 1;

                CameraIsp_RawStoreConfig(eRawStoreNode_P1HEAD, &tRawStoreCfg);

                DrvIsp_IMI_Enable(hIsp, pChData->nEnIspHdrIMI, g_tIspMidHandler.tP1Buf.nMiuAddr);

                if (pChData->nEnIspHdrIMI)
                {
                    DrvIsp_DMA_RingBufferSetSize(hIsp, 1, (g_tIspMidHandler.tP1Buf.nBufSize + g_tIspMidHandler.tP1Buf.nWidth - 1) / g_tIspMidHandler.tP1Buf.nWidth - 1);

                    if (!tRawStoreCfg.nIsRawStoreRingMode || (tRawStoreCfg.eIspDataPrecision != ISP_DATAPRECISION_FBC_12))
                        CamOsPrintf("\n[IMI Warning] HDR IMI enabled in Non-RingMode & Non-FBC......");
                }
            }

            {
                CameraRawFetchCfg_t tRawFetchCfg;

                memset(&tRawFetchCfg, 0, sizeof(CameraRawFetchCfg_t));

                switch (ptIspAttr->eIspDataPrecision)
                {
                case ISP_DATAPRECISION_8:
                    ISPMID_INFO("HDR 8-bits\n");
                    break;
                case ISP_DATAPRECISION_10:
                    tRawFetchCfg.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
                    ISPMID_INFO("HDR 10-bits\n");
                    break;
                case ISP_DATAPRECISION_12:
                    tRawFetchCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
                    ISPMID_INFO("HDR 12-bits\n");
                    break;
                default:
                    ISPMID_ERR("[%s] data precision error!! fmt: %d\n", __FUNCTION__, ptIspAttr->eIspDataPrecision);
                case ISP_DATAPRECISION_16:
                    tRawFetchCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                    ISPMID_INFO("HDR 16-bits\n");
                    break;
                case ISP_DATAPRECISION_FBC_12:
                    tRawFetchCfg.ePixelFmt = eCameraPixelFormat_BayerFbc12;
                    ISPMID_INFO("HDR FBC12\n");
                    break;
                }

                tRawFetchCfg.eBayerID = (CameraBayerID_e)ptIspAttr->eSnrBayerID;
                tRawFetchCfg.nWidth = g_tIspMidHandler.tP1Buf.nWidth;
                tRawFetchCfg.nHeight = g_tIspMidHandler.tP1Buf.nHeight;
                tRawFetchCfg.nPitch = g_tIspMidHandler.tP1Buf.nPitch;
                tRawFetchCfg.nStartX = 0;
                tRawFetchCfg.nPhysAddr = g_tIspMidHandler.tP1Buf.nMiuAddr;
                tRawFetchCfg.nIsRawFetchAutoMode = 1;
                tRawFetchCfg.nIsRawFetchRingMode = 1;
                tRawFetchCfg.eHdrType = (CameraHDRType_e)ptIspAttr->eHdrType;

                CameraIsp_RawFetchConfig(eRawFetchNode_P1HEAD, &tRawFetchCfg);
            }
        }

        DrvIsp_RawStorePipeDisable(hIsp, 0);
        DrvIsp_RawFetchPipeDisable(hIsp, 0);
    }

    return 0;
}

int CameraIsp_HdrPipeDeInit(u32 nPipe, IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pChData || !hIsp)
        return -1;

    DrvIsp_DMA_DoubleBuffEnable(hIsp, nPipe, 0);

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        if ((nPipe == 0) && IspMid_IsEnableHdrPipe(pChData->eRunningMode))
        {
            DrvIsp_RawStorePipeDisable(hIsp, 1);
            DrvIsp_RawFetchPipeDisable(hIsp, 1);

            DrvIsp_DMA_CompressEnable(hIsp, 0);
            DrvIsp_DMA_FbcEnable(hIsp, 1, 0);
            DrvIsp_DMA_FbdEnable(hIsp, 1, 0);

            DrvIsp_DMA_WdmaFifoConfig(hIsp, 0);

            DrvIsp_HDREnable(hIsp, 0);
            DrvIsp_DMA_RingBufferEnable(hIsp, 1, 0);
            DrvIsp_WdmaSetFrameIndexMode(hIsp, 1, 0);
            DrvIsp_RdmaSetFrameIndexMode(hIsp, 1, 0);
        }
    }
    else
    {
        if (nPipe == 0)
        {
            if (IspMid_IsEnableHdrPipe(pChData->eRunningMode))
            {
                DrvIsp_RawFetchPipeDisable(hIsp, 0);
                DrvIsp_RawFetchPipeDisable(hIsp, 1);

                DrvIsp_DMA_FbdEnable(hIsp, 0, 0);
                DrvIsp_DMA_FbdEnable(hIsp, 1, 0);

                DrvIsp_HDREnable(hIsp, 0);
                DrvIsp_DMA_RingBufferEnable(hIsp, 1, 0);
            }
            else
            {
                DrvIsp_RawFetchPipeDisable(hIsp, 0);

                DrvIsp_DMA_FbdEnable(hIsp, 0, 0);
            }
        }
        else
        {
            DrvIsp_RawFetchPipeDisable(hIsp, 0);

            DrvIsp_DMA_FbdEnable(hIsp, 0, 0);
        }
    }

    DrvIsp_DMA_DoubleBuffEnable(hIsp, nPipe, 1);

    DrvIsp_IMI_Enable(hIsp, 0, 0);

    return 0;
}

static int CameraIsp_RawFetchConfig(CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    unsigned int nRawFetchCh;
    IspRdmaCfg_t tIspRawFetchCfg;

    if (!hIsp || !ptRawFetchCfg)
        return -1;

    memset(&tIspRawFetchCfg, 0, sizeof(IspRdmaCfg_t));

    switch (eRawFetchNode)
    {
    case eRawFetchNode_P0HEAD:
        nRawFetchCh = 0;
        break;
    case eRawFetchNode_P1HEAD:
        nRawFetchCh = 1;
        break;
    default:
        return -1;
    }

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
        break;
    case eCameraPixelFormat_BayerFbc12:
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
        tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
        break;
    case eCameraPixelFormat_Bayer16BPP:
    default:
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_16;
        tIspRawFetchCfg.eColorSpace = ISP_COLOR_SPACE_BAYER;
        break;
    }

    if (ptRawFetchCfg->nIsRawFetchRingMode && ptRawFetchCfg->nIsRawFetchAutoMode
        && ((tIspRawFetchCfg.eIspDataPrecision == ISP_DATAPRECISION_10) || (tIspRawFetchCfg.eIspDataPrecision == ISP_DATAPRECISION_12)))
    {
        tIspRawFetchCfg.eIspDataPrecision = ISP_DATAPRECISION_FBC_12;
    }

    if (tIspRawFetchCfg.eIspDataPrecision == ISP_DATAPRECISION_FBC_12)
    {
        DrvIsp_DMA_FbdFrameWidth(hIsp, nRawFetchCh, ptRawFetchCfg->nWidth);
        DrvIsp_DMA_FbdEnable(hIsp, nRawFetchCh, 1);
    }
    else
    {
        DrvIsp_DMA_FbdEnable(hIsp, nRawFetchCh, 0);
    }

    switch (ptRawFetchCfg->eBayerID)
    {
    case eCamerBayerID_RG:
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

    if ((ptRawFetchCfg->eYuvOrder == E_CAMERA_YUV422_YUYV) || (ptRawFetchCfg->eYuvOrder == E_CAMERA_YUV422_YVYU))
        tIspRawFetchCfg.eYuvOrder = YUV422_YC;
    else
        tIspRawFetchCfg.eYuvOrder = YUV422_CY;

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

    DrvIsp_RDMA_GetMiuReqParam(ptRawFetchCfg->nWidth, ptRawFetchCfg->nHeight, &tIspRawFetchCfg.u8MiuReqThrd, &tIspRawFetchCfg.u8MiuReqMax);

    if (ptRawFetchCfg->nPitch && ptRawFetchCfg->nWidth && ptRawFetchCfg->nHeight)
    {
        tIspRawFetchCfg.u32Width = ptRawFetchCfg->nWidth;
        tIspRawFetchCfg.u32Height = ptRawFetchCfg->nHeight;
        tIspRawFetchCfg.u32Pitch = ptRawFetchCfg->nPitch;
        tIspRawFetchCfg.u32StartX = ptRawFetchCfg->nStartX;
        tIspRawFetchCfg.nIsHeadTail = 1;
        tIspRawFetchCfg.nIsRawFetchAutoMode = ptRawFetchCfg->nIsRawFetchAutoMode;
        tIspRawFetchCfg.nIsRawFetchRingMode = ptRawFetchCfg->nIsRawFetchRingMode;

        DrvIsp_RawFetchPipeConfig(hIsp, nRawFetchCh, &tIspRawFetchCfg);
    }

    if (ptRawFetchCfg->nPhysAddr)
    {
        u32 u32TempMiuAddr = (ptRawFetchCfg->nPhysAddr + 0xF) & 0x7FFFFFF0;

        DrvIsp_RdmaMiuSel(hIsp, nRawFetchCh, (u32TempMiuAddr >= GetMiuSelBoundry()) ? 1 : 0);

        if (ptRawFetchCfg->nIsRawFetchRingMode)
        {
            DrvIsp_RdmaSetFrameIndexMode(hIsp, nRawFetchCh, 1);

            DrvIsp_RdmaUpdateBaseAddrEx(hIsp, nRawFetchCh, u32TempMiuAddr, 0);
            DrvIsp_RdmaUpdateBaseAddrEx(hIsp, nRawFetchCh, u32TempMiuAddr, 1);
        }
        else
        {
            DrvIsp_RdmaSetFrameIndexMode(hIsp, nRawFetchCh, 0);

            DrvIsp_RawFetchPipeUpdateAddr(hIsp, nRawFetchCh, u32TempMiuAddr);
        }
    }

    return 0;
}

int CameraRawFetch(u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
{
    int ret;
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if ((g_nIspSkipFuncFlag & 0x800) && g_tIspMidHandler.tP1Buf.nMiuAddr)
    {
        static int nTempDebugFetchCounter = 0;

        if (nTempDebugFetchCounter++ < 3)
            CamOsPrintf("\n[%s] Ch=%d, Force to 0x%x", __FUNCTION__, nSerialCh, g_tIspMidHandler.tP1Buf.nMiuAddr);
        ptRawFetchCfg->nPhysAddr = g_tIspMidHandler.tP1Buf.nMiuAddr;
    }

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
    int ret;
    unsigned int nRawFetchCh;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    MHAL_CMDQ_CmdqInterface_t *pCmdqIF;
    IspMidChData_t *pChData;
    u16 uTempTrigStateMachine;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if (!hIsp)
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return -1;
    }

    pChData = g_tIspMidHandler.pChData[nSerialCh];
    if (!pChData || !pChData->bChEnabled)
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return -1;
    }

    switch (eNode)
    {
    case eRawFetchNode_P0HEAD:
        nRawFetchCh = 0;
        break;
    case eRawFetchNode_P1HEAD:
        nRawFetchCh = 1;
        break;
    default:
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return -1;
    }

    CameraIsp_MaskIspInput(pChData->eRunningMode, nRawFetchCh, 0);

    pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
    if (g_tIspMidHandler.nCmdQBufMode && pCmdqIF)
    {
        uTempTrigStateMachine = 0x55;
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
        DrvIsp_RawFetchPipeTrigger(hIsp, nRawFetchCh);
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
    }
    else if (pCmdqIF)
    {
        pCmdqIF->MHAL_CMDQ_CmdqPollRegBits(pCmdqIF, 0x1302F4, 0x5A5A, 0xFFFF, 1);

        DrvIsp_RawFetchPipeTrigger(hIsp, nRawFetchCh);
        uTempTrigStateMachine = 2;

        if (((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 0) && (nRawFetchCh == 0))
            || ((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 1) && (nRawFetchCh == 1)))
        {
            DrvIsp_SetRdmaFenceID(hIsp, ISP_DMA_PIPE1, nSerialCh | 0x4000);

            if (nRawFetchCh == 0)
            {
                DrvIsp_ClrCmdqIrq(hIsp, 0x200);
                CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_RDMA0_DONE);
                DrvIsp_ClrCmdqIrq(hIsp, 0x200);
            }

            DrvIsp_ClrCmdqIrq(hIsp, 0x1);
            CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_IDLE);
            DrvIsp_ClrCmdqIrq(hIsp, 0x1);

            DrvIsp_SetRdmaFenceID(hIsp, ISP_DMA_PIPE0, g_tIspMidHandler.nRdmaFenceID);
            DrvIsp_SetRdmaFenceID(hIsp, ISP_DMA_PIPE1, nSerialCh);

            DrvIsp_ExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 0);

            CameraIsp_MaskIspInput(pChData->eRunningMode, 0, 1);
            if ((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 1) && (nRawFetchCh == 1))
                CameraIsp_MaskIspInput(pChData->eRunningMode, 1, 1);

            uTempTrigStateMachine = 3;
        }
    }
    else
    {
        uTempTrigStateMachine = 0xAA;
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
        DrvIsp_RawFetchPipeTrigger(hIsp, nRawFetchCh);
    }

    if (IspMid_IsFrameMode(pChData->eRunningMode) && (uTempTrigStateMachine != 3))
    {
        if (((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 0) && (nRawFetchCh == 0))
            || ((IspMid_IsEnableHdrPipe(pChData->eRunningMode) == 1) && (nRawFetchCh == 1)))
        {
            CamOsPrintf("\n[%s] TrigStateMachine=%d-", __FUNCTION__, uTempTrigStateMachine);
        }
    }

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

            DrvIsp_DMA_RingBufferSetSize(hIsp, nRawStoreCh, (ptRawStoreCfg->nHeight ? ((g_tIspMidHandler.tP1Buf.nHeight + 7) >> 3) : g_tIspMidHandler.tP1Buf.nHeight) - 1);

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

inline void CameraISP_ImageStoreLineCntHitProc(void *pData, void *pParam)
{
    u32 nSerialCh = (u32)pData;
    IspMidChData_t *pChData;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pChData = (nSerialCh < 32) ? g_tIspMidHandler.pChData[nSerialCh] : NULL;
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 7636);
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
    case eRawStoreNode_ISP1OUT:
    {
        ISP_EXT_WDMA_ATTR tIspExtWdmaAttr;
        MS_BOOL bForceRiuEnable;

        if (ptRawStoreCfg->u16DmaEn && (eNode == eRawStoreNode_ISPOUT))
            DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, CameraISP_ImageStoreLineCntHitProc, (void *)nSerialCh);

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

        if ((eNode == eRawStoreNode_ISPOUT) || (eNode == eRawStoreNode_ISPOUT_CROP) || (eNode == eRawStoreNode_ISP1OUT))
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

        if (eNode == eRawStoreNode_ISP1OUT)
            tIspExtWdmaAttr.bIsIsp1 = 1;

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
    case eRawStoreNode_WDMA_PIPE:
        ISPMID_DBG("[%s] WdmaPipe=%d", __FUNCTION__, ptRawStoreCfg->nWdmaPipeId);
    case eRawStoreNode_P0HEAD:
    case eRawStoreNode_P1HEAD:
        ISPMID_DBG("ISP %d WDMA: W=%u , H=%u, Pitch=%u, Fmt=%d, BufAddr=0x%X\n", eNode, ptRawStoreCfg->nWidth, ptRawStoreCfg->nHeight, ptRawStoreCfg->nPitch[0], ptRawStoreCfg->ePixelFmt, ptRawStoreCfg->nPhysAddr[0]);
        ISPMID_DBG("CmdqBufMode = %d, pCmdqIF = %p\n", g_tIspMidHandler.nCmdQBufMode, g_tIspMidHandler.pCurMhalCmdQ);

        pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
        if (g_tIspMidHandler.nCmdQBufMode && pCmdqIF)
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
            ret = CameraIsp_RawStoreConfig(eNode, ptRawStoreCfg);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        else if (pCmdqIF)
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

int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize);

int CameraIspAlgo_LoadIQFile(u32 nCh, void **hnd)
{
    void *pIqBuf = NULL;
    int nIqSize;
    int nRetFileSize = 0, nAllocSize;
    int nChecksum = 0;

    if (!hnd)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 7847);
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
        if (*(int *)pIqBuf != nChecksum)
        {
            ISPMID_ERR("%s, bad checksum 0x%x (0x%x), use the default iq\n", __FUNCTION__, *(int *)pIqBuf, nChecksum);
            nRetFileSize = IspAlgoReadIqBinH(pIqBuf, nIqSize);
            nChecksum = cfg_InitBinInfo(*hnd, pIqBuf);
        }

        if ((nRetFileSize > 0) && (*(int *)pIqBuf == nChecksum))
        {
            CamOsMemRelease(pIqBuf);
            return 0;
        }
    }

    ISPMID_ERR("%s, error!nRetFileSize = %d, checksum = 0x%x, *pIqBuf = 0x%x\n", __FUNCTION__, nRetFileSize, nChecksum, pIqBuf ? *(int *)pIqBuf : 0);
    if (pIqBuf)
        CamOsMemRelease(pIqBuf);

    return -1;
}

inline void CameraIspAlgo_UnloadIQFile(u32 nSensorId, void **hnd)
{
    if (!hnd)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 7893);
        return;
    }

    cfg_ReleaseDBGInfo((ISP_DBGBUF_HANDLE **)hnd);
}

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
        if (pAvgs && u32VirAddr)
            memcpy((void *)u32VirAddr, pAvgs, nCopySize);
    }
    else if (u32BufType == 1)
    {
        pAvgs = pChData->tRefStatisticsBuf.pAWB;
        nCopySize = 0x8700;
        if (pAvgs && u32VirAddr)
            memcpy((void *)u32VirAddr, pAvgs, nCopySize);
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

    if ((nCh >= 32) || !pChData || !pAvgs || !pBlkX || !pBlkY)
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

    if ((nCh >= 32) || !pChData || !pAvgs || !pBlkX || !pBlkY)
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

    if ((nCh >= 32) || !pChData || !pHisto)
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
        memcpy(pHisto, pChData->tRefStatisticsBuf.pHisto1, nCopySize);
        break;
    case 2:
        if (!pChData->tRefStatisticsBuf.pHisto0_Short_Frame)
            return 0;
        memcpy(pHisto, pChData->tRefStatisticsBuf.pHisto0_Short_Frame, nCopySize);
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

    if ((nCh >= 32) || !pChData || !pAvgs)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (!pChData->bChEnabled || (row_num >= 16))
        return 0;

    if (!pChData->tRefStatisticsBuf.pAF)
        return 0;

    nCopySize = (nBufSize >= 448) ? 448 : nBufSize;
    memcpy(pAvgs, (void *)((u32)pChData->tRefStatisticsBuf.pAF + nCopySize * row_num), nCopySize);

    return nCopySize;
}

int CameraGetRgbIrHistoStats(int nCh, unsigned int nBufSize, u16 *pHisto)
{
    unsigned int nCopySize;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

    if ((nCh >= 32) || !pChData || !pHisto)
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

    if ((nCh < 32) && pROI_data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode & 0x20)
            return ret_val;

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
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && pROI_data)
    {
        pChData = g_tIspMidHandler.pChData[nCh];
        if (pChData)
        {
            pROI_data->mode = pChData->tIspAttr.tAfWin.u16AfRoiMode;
            pROI_data->u32_vertical_block_number = pChData->tIspAttr.tAfWin.u16VerticalBlockNum;
        }
    }

    return ret_val;
}

int CameraSetAF_YParam(int nCh, MS_CAM_AF_YPARAM *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && pdata && pChData && hIsp)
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
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && pdata)
    {
        pChData = g_tIspMidHandler.pChData[nCh];
        if (pChData)
        {
            pdata->r = pChData->tIspAttr.tAfYParam.r;
            pdata->g = pChData->tIspAttr.tAfYParam.g;
            pdata->b = pChData->tIspAttr.tAfYParam.b;
        }
    }

    return ret_val;
}

int CameraSetAF_Source(int nCh, MS_CAM_AF_SOURCE_e *pdata)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && pdata && pChData && hIsp)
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
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && pdata)
    {
        pChData = g_tIspMidHandler.pChData[nCh];
        if (pChData)
        {
            *pdata = pChData->tIspAttr.u8AfSource;
        }
    }

    return ret_val;
}

int CameraSetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, u8 Win_id)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && pAFWin && pChData && hIsp)
    {
        if (g_Cus3ABypassMode & 0x20)
            return ret_val;

        memcpy(&pChData->tIspAttr.tAfWin.AfSubWin[Win_id], pAFWin, sizeof(IspAfSubWin_t));

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ISP_AF_WIN af_win;
            u32 nWidth = pChData->tIspAttr.tAfWin.u32InWidth;
            u32 nHeight = pChData->tIspAttr.tAfWin.u32InHeight;

            af_win.x_start = (nWidth * pAFWin->start_x) >> 10;
            af_win.x_end = (nWidth * pAFWin->end_x) >> 10;
            af_win.y_start = (nHeight * pAFWin->start_y) >> 10;
            af_win.y_end = (nHeight * pAFWin->end_y) >> 10;

            ret_val = DrvIsp_SetAfWin(hIsp, &af_win, Win_id, nWidth, nHeight);
        }
    }

    return ret_val;
}

int CameraGetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, u8 Win_id)
{
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && pAFWin && (pChData = g_tIspMidHandler.pChData[nCh]) && pChData->tSrInfo.nWidth && pChData->tSrInfo.nHeight)
    {
        memcpy(pAFWin, &pChData->tIspAttr.tAfWin.AfSubWin[Win_id], sizeof(MS_CAM_AF_WIN));
    }
    else
    {
        memset(pAFWin, 0, sizeof(MS_CAM_AF_WIN));
    }

    return ret_val;
}

int CameraSetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && pAFFilterAttr && pChData && hIsp)
    {
        if (g_Cus3ABypassMode & 0x20)
            return ret_val;

        memcpy(&pChData->tIspAttr.tAfFilterAttr, pAFFilterAttr, sizeof(ISP_AF_FILTER_ATTR));

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfFilterAttr(hIsp, &pChData->tIspAttr.tAfFilterAttr);
        }
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8324);
    }

    return ret_val;
}

int CameraGetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && pAFFilterAttr && (pChData = g_tIspMidHandler.pChData[nCh]))
    {
        memcpy(pAFFilterAttr, &pChData->tIspAttr.tAfFilterAttr, sizeof(ISP_AF_FILTER_ATTR));
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8353);
    }

    return ret_val;
}

int CameraSetAFFilterSq(int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode & 0x20)
            return ret_val;

        memcpy(&pChData->tIspAttr.tAfFilterSq, data, sizeof(ISP_AF_FILTERSQ));

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfFilterSq(hIsp, (const ISP_AF_FILTERSQ *)data);
        }
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8375);
    }

    return ret_val;
}

int CameraGetAFFilterSq(int nCh, void *data)
{
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && data && (pChData = g_tIspMidHandler.pChData[nCh]))
    {
        memcpy(data, &pChData->tIspAttr.tAfFilterSq, sizeof(ISP_AF_FILTERSQ));
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8399);
    }

    return ret_val;
}

int CameraSetAFPreFilter(int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode & 0x20)
            return ret_val;

        memcpy(&pChData->tIspAttr.tAfPreFilter, data, sizeof(ISP_AF_PRE_FILTER));

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfPreFilter(hIsp, (const ISP_AF_PRE_FILTER *)data);
        }
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8416);
    }

    return ret_val;
}

int CameraGetAFPreFilter(int nCh, void *data)
{
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && data && (pChData = g_tIspMidHandler.pChData[nCh]))
    {
        memcpy(data, &pChData->tIspAttr.tAfPreFilter, sizeof(ISP_AF_PRE_FILTER));
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8440);
    }

    return ret_val;
}

int CameraSetAFYMap(int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode & 0x20)
            return ret_val;

        memcpy(&pChData->tIspAttr.tAfYMap, data, sizeof(ISP_AF_YMAP));

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfYMap(hIsp, (const ISP_AF_YMAP *)data);
        }
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8456);
    }

    return ret_val;
}

int CameraGetAFYMap(int nCh, void *data)
{
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && data && (pChData = g_tIspMidHandler.pChData[nCh]))
    {
        memcpy(data, &pChData->tIspAttr.tAfYMap, sizeof(ISP_AF_YMAP));
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8480);
    }

    return ret_val;
}

int CameraSetAFLdg(int nCh, const void *data)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && data && pChData && hIsp)
    {
        if (g_Cus3ABypassMode & 0x20)
            return ret_val;

        memcpy(&pChData->tIspAttr.tAfLdg, data, sizeof(ISP_AF_LDG));

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetAfLdg(hIsp, (const ISP_AF_LDG *)data);
        }
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8496);
    }

    return ret_val;
}

int CameraGetAFLdg(int nCh, void *data)
{
    IspMidChData_t *pChData;
    int ret_val = 0;

    if ((nCh < 32) && data && (pChData = g_tIspMidHandler.pChData[nCh]))
    {
        memcpy(data, &pChData->tIspAttr.tAfLdg, sizeof(ISP_AF_LDG));
    }
    else
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8520);
    }

    return ret_val;
}

int CameraGetAeInitStatus(int nCh, CusAeInitParam_t *pStatus)
{
    IspMidChData_t *pChData;
    SensorShutterInfo_t ShutterInfo, ShutterHdrShortInfo;
    u32 GainMinInfo, GainMaxInfo;
    u32 GainHdrShortMinInfo, GainHdrShortMaxInfo;
    unsigned int nVifCh;
    u32 nSensorPlaneMode = 0;
    u32 ulSensorFPS = 30000;
    u32 nCurUs = 0, nCurGain = 0;

    pChData = g_tIspMidHandler.pChData[nCh];
    if ((nCh >= 32) || !pChData || !pStatus)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if (!(pChData->nCtrlFlag & 0x10))
        return 0;

    if (!IspMid_IsSensorBindExist(pChData->nSensorID))
    {
        memset(pStatus, 0, sizeof(CusAeInitParam_t));
        pStatus->Size = sizeof(CusAeInitParam_t);
        pStatus->shutter = 300;
        pStatus->shutter_step = 14814;
        pStatus->shutter_min = 29628 / 1000;
        pStatus->shutter_max = 333333333 / 1000;
        pStatus->sensor_gain = 1024;
        pStatus->sensor_gain_min = 1024;
        pStatus->sensor_gain_max = 1024 * 177;
        pStatus->isp_gain = 1024;
        pStatus->isp_gain_max = 0x3FFF;
        pStatus->FNx10 = 18;
        pStatus->fps = ulSensorFPS;
        pStatus->AvgBlkX = pChData->tIspAttr.tAeWin.u2BlkNum_x;
        pStatus->AvgBlkY = pChData->tIspAttr.tAeWin.u2BlkNum_y;
        return 0;
    }

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

    if (DrvSensorGetPlaneMode(pChData->nSensorID, &nSensorPlaneMode))
        nSensorPlaneMode = 0;

    if (nSensorPlaneMode)
    {
        if (DrvSensorGetShutterInfo(nVifCh, &ShutterHdrShortInfo))
            return -1;
        if (DrvSensorGetAEMinMaxGain(nVifCh, &GainHdrShortMinInfo, &GainHdrShortMaxInfo))
            return -1;
        if (DrvSensorGetShutterInfo(nVifCh + CameraIsp_GetVifHdrChOffset(), &ShutterInfo))
            return -1;
        if (DrvSensorGetAEMinMaxGain(nVifCh + CameraIsp_GetVifHdrChOffset(), &GainMinInfo, &GainMaxInfo))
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

    if (DrvSensorGetFPS(pChData->nSensorID, &ulSensorFPS))
        return -1;

    if (ulSensorFPS < 1000)
    {
        CamOsPrintf("[%s] Change Sensor FPS unit: %d --> %d\r\n", __FUNCTION__, ulSensorFPS, ulSensorFPS * 1000);
        ulSensorFPS = ulSensorFPS * 1000;
    }

    memset(pStatus, 0, sizeof(CusAeInitParam_t));
    pStatus->Size = sizeof(CusAeInitParam_t);
    pStatus->shutter = 300;
    pStatus->shutter_step = ShutterInfo.step;
    pStatus->shutter_min = ShutterInfo.min / 1000;
    pStatus->shutter_max = ShutterInfo.max / 1000;
    pStatus->sensor_gain = GainMaxInfo;
    pStatus->sensor_gain_min = GainMinInfo;
    pStatus->sensor_gain_max = GainMaxInfo;
    pStatus->shutterHDRShort_step = ShutterHdrShortInfo.step;
    pStatus->shutterHDRShort_min = ShutterHdrShortInfo.min / 1000;
    pStatus->shutterHDRShort_max = ShutterHdrShortInfo.max / 1000;
    pStatus->sensor_gainHDRShort_min = GainHdrShortMinInfo;
    pStatus->sensor_gainHDRShort_max = GainHdrShortMaxInfo;

    if (ulSensorFPS > 30000)
    {
        pStatus->shutter_max = 1000000000 / ulSensorFPS;
        pStatus->shutterHDRShort_max = pStatus->shutter_max;
        CamOsPrintf("[%s] Change shutter_max: %d --> %d\r\n", __FUNCTION__, ShutterInfo.max / 1000, pStatus->shutter_max);
    }

    if (nSensorPlaneMode)
        nVifCh += CameraIsp_GetVifHdrChOffset();

    if (DrvSensorGetUs(nVifCh, &nCurUs) == 0 && nCurUs)
        pStatus->shutter = nCurUs;
    if (DrvSensorGetGain(nVifCh, &nCurGain) == 0 && nCurGain)
        pStatus->sensor_gain = nCurGain;

    pStatus->isp_gain = 1024;
    pStatus->isp_gain_max = 0x3FFF;
    pStatus->FNx10 = 18;
    pStatus->fps = ulSensorFPS;
    pStatus->AvgBlkX = pChData->tIspAttr.tAeWin.u2BlkNum_x;
    pStatus->AvgBlkY = pChData->tIspAttr.tAeWin.u2BlkNum_y;

    return 0;
}

int CameraGetAeCurStatus(int nCh, CusAEInfo_t *pStatus)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    u32 u32Fps = 0;

    if ((nCh >= 32) || !pChData || !pStatus)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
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
        DrvSensorGetFPS(pChData->nSensorID, &u32Fps);
        pStatus->CurFPS = u32Fps;
        CameraIspAlgo_GetAeHdrModeBySensorGainShutter(pChData->tSrInfo.nAEGainCtrlNum, pChData->tSrInfo.nAEShutterCtrlNum, pChData->eRunningMode, &pStatus->HDRCtlMode);
        pStatus->PreWeightY = pChData->tAe.tAeOutput.CurYx10;
    }

    return 0;
}

int CameraSetAeParam(int nCh, CusAEResult_t *pInput)
{
    IspMidChData_t *pChData = ((u32)nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    AeOutput_t *pAe;
    unsigned int nVifCh;

    if ((nCh >= 32) || !pChData || !pInput)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    pAe = &pChData->tAe.tAeOutput;
    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

    if ((pChData->nCtrlFlag & 0x10) && (pChData->nFlagCus3A & 0x2))
    {
        if (pInput->Change)
        {
            pAe->Shutter = pInput->Shutter;
            pAe->SensorGain = pInput->SensorGain;
            pAe->IspGain = pInput->IspGain;
            pAe->ShutterHDR = pInput->ShutterHdrShort;
            pAe->SensorGainHDR = pInput->SensorGainHdrShort;
            pAe->IspGainHDR = pInput->IspGainHdrShort;
            pAe->IRGain = 1024;
            pAe->i4BVx16384 = pInput->u4BVx16384;
            pAe->CurYx10 = pInput->AvgY * 10;
            pAe->AvgYx10 = pInput->AvgY * 10;
            pAe->CurY1x10 = pInput->AvgY * 10;
            pAe->AvgY1x10 = pInput->AvgY * 10;
            pAe->IsStable = MS_FALSE;
            pAe->IsReachBoundary = MS_FALSE;
            pAe->HistMaxY = 0;
            pAe->Change = pInput->Change;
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
            if (IspMid_IsSync3AMode(pChData) && (pChData->nSync3AType & eCameraSync3A_AE))
                CameraIsp_Sync3AApplyResult(nCh, pChData, 1);
        }
    }

    return 0;
}

int CameraGetAwbCurStatus(int nCh, CusAWBInfo_t *pStatus)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    AwbOutput_t *pAwb;
    AeOutput_t *pAe;

    if ((nCh >= 32) || !pChData || !pStatus)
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
    AwbOutput_t *pAwb;
    IspMidChData_t *pMember;
    u32 i;

    if ((nCh >= 32) || !pChData || !pParam)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    if ((pChData->nCtrlFlag & 0x20) && (pChData->nFlagCus3A & 0x8) && pParam->Change)
    {
        pAwb = &pChData->tAwb.tAwbOutput;

        pAwb->tGain.nRgain = pParam->R_gain;
        pAwb->tGain.nGrgain = pParam->G_gain;
        pAwb->tGain.nGbgain = pParam->G_gain;
        pAwb->tGain.nBgain = pParam->B_gain;
        pAwb->nColorTmp = pParam->ColorTmp;
        pChData->bForceIqUpdate = 1;

        if (IspMid_IsSync3AMode(pChData) && (pChData->nSync3AType & eCameraSync3A_AWB))
        {
            for (i = 0; i < 32; i++)
            {
                pMember = g_tIspMidHandler.pChData[i];
                if (pMember && (pMember != pChData) && (pMember->nSync3AGroupId == pChData->nSync3AGroupId))
                {
                    pMember->tAwb.tAwbOutput = *pAwb;
                    pMember->bForceIqUpdate = 1;
                }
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

    if ((nCh >= 32) || !pChData || !hIsp)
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
    pChData->tIspAttr.tAeWinCrop.x = (pstRect->x * pChData->tIspAttr.u16InWidth) >> 10;
    pChData->tIspAttr.tAeWinCrop.y = (pstRect->y * pChData->tIspAttr.u16InHeight) >> 10;
    pChData->tIspAttr.tAeWinCrop.w = (pstRect->w * pChData->tIspAttr.u16InWidth) >> 10;
    pChData->tIspAttr.tAeWinCrop.h = (pstRect->h * pChData->tIspAttr.u16InHeight) >> 10;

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

    if ((nCh < 32) && pChData && hIsp && !(g_Cus3ABypassMode & 0x10))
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

    pChData->tIspAttr.tAwbWinCrop.x = (pstRect->x * pChData->tIspAttr.u16InWidth) >> 10;
    pChData->tIspAttr.tAwbWinCrop.y = (pstRect->y * pChData->tIspAttr.u16InHeight) >> 10;
    pChData->tIspAttr.tAwbWinCrop.w = (pstRect->w * pChData->tIspAttr.u16InWidth) >> 10;
    pChData->tIspAttr.tAwbWinCrop.h = (pstRect->h * pChData->tIspAttr.u16InHeight) >> 10;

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
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;

    if ((nCh < 32) && pChData && hIsp && pnBlkNumX && pnBlkNumY && pacc_enh_ratio)
    {
        *pnBlkNumX = pChData->tIspAttr.tAwbWin.u2BlkNum_x;
        *pnBlkNumY = pChData->tIspAttr.tAwbWin.u2BlkNum_y;
        *pacc_enh_ratio = pChData->tIspAttr.tAwbWin.AccEnhanceRatio;
    }

    return ret_val;
}

int CameraSetHistoWins(int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;
    ISP_HISTO_WIN isp_histo_win;

    if ((nCh < 32) && pHistoWin && pChData && hIsp && !(g_Cus3ABypassMode & 0x8))
    {
        isp_histo_win.u2Stawin_x_offset = pHistoWin->u2Stawin_x_offset;
        isp_histo_win.u2Stawin_x_size = pHistoWin->u2Stawin_x_size;
        isp_histo_win.u2Stawin_y_offset = pHistoWin->u2Stawin_y_offset;
        isp_histo_win.u2Stawin_y_size = pHistoWin->u2Stawin_y_size;

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            ret_val = DrvIsp_SetHistoWins(hIsp, &isp_histo_win, pHistoWin->u2WinIdx);
        }
    }

    return ret_val;
}

int CameraGetHistoWins(int nCh, MS_CAM_AE_HIST_WIN *pHistoWin)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val = 0;
    ISP_HISTO_WIN isp_histo_win;

    if ((nCh < 32) && pHistoWin && pChData)
    {
        if (hIsp)
        {
            ret_val = DrvIsp_GetHistoWins(hIsp, &isp_histo_win, pHistoWin->u2WinIdx);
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
    }

    return ret_val;
}

int CameraGetAfCurStatus(int nCh, CusAFInfo_t *pStatus)
{
    IspMidChData_t *pChData = ((u32)nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    unsigned int nVifCh;
    u32 nCurPos = 0, nMaxPos = 0, nMinPos = 0;

    if ((nCh >= 32) || !pChData || !pStatus)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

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
    IspMidChData_t *pChData = ((u32)nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    unsigned int nVifCh;

    if ((nCh >= 32) || !pChData || !pInput)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

    if ((pChData->nFlagCus3A & 0x10) && pInput->Change)
    {
        DrvVcmSetPos(nVifCh, pInput->NextPos);
    }

    return 0;
}

int CameraIsp_EnableChannel3A(unsigned int nSerialCh, u32 nFlagCus3A)
{
    IspMidChData_t *pChData = (nSerialCh < 32) ? g_tIspMidHandler.pChData[nSerialCh] : NULL;

    if (nSerialCh >= 32)
    {
        ISPMID_ERR("%s, ch:%u out-of-range!\n", __FUNCTION__, nSerialCh);
        return -1;
    }

    if (!pChData)
    {
        ISPMID_INFO("Cus3A Ch:[%u], data:%p\n", nSerialCh, pChData);
        return 0;
    }

    if ((nFlagCus3A & 0x2) && !(CameraIspGetCus3ABypass() & 0x1) && (pChData->nCtrlFlag & 0x10))
        pChData->nFlagCus3A |= 0x2;
    else
        pChData->nFlagCus3A &= ~0x2;

    if ((nFlagCus3A & 0x8) && !(CameraIspGetCus3ABypass() & 0x2) && (pChData->nCtrlFlag & 0x20))
        pChData->nFlagCus3A |= 0x8;
    else
        pChData->nFlagCus3A &= ~0x8;

    if ((nFlagCus3A & 0x10) && !(CameraIspGetCus3ABypass() & 0x4) && (pChData->nCtrlFlag & 0x40))
        pChData->nFlagCus3A |= 0x10;
    else
        pChData->nFlagCus3A &= ~0x10;

    CameraIsp_3A_FrameCntInit(pChData, nSerialCh);

    return 0;
}

int CameraIsp_EnableCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn)
{
    if (nSerialCh >= 32)
    {
        ISPMID_ERR("%s, ch:%u out-of-range!\n", __FUNCTION__, nSerialCh);
        return -1;
    }

    if (pEn && pEn->bAE && !(CameraIspGetCus3ABypass() & 0x1))
        g_tIspMidHandler.nFlagCus3A[nSerialCh] |= 0x2;
    else
        g_tIspMidHandler.nFlagCus3A[nSerialCh] &= ~0x2;

    if (pEn && pEn->bAWB && !(CameraIspGetCus3ABypass() & 0x2))
        g_tIspMidHandler.nFlagCus3A[nSerialCh] |= 0x8;
    else
        g_tIspMidHandler.nFlagCus3A[nSerialCh] &= ~0x8;

    if (pEn && pEn->bAF && !(CameraIspGetCus3ABypass() & 0x4))
        g_tIspMidHandler.nFlagCus3A[nSerialCh] |= 0x10;
    else
        g_tIspMidHandler.nFlagCus3A[nSerialCh] &= ~0x10;

    CameraIsp_EnableChannel3A(nSerialCh, g_tIspMidHandler.nFlagCus3A[nSerialCh]);

    if (pEn)
    {
        ISPMID_DBG("[%d] AE=%d, AWB=%d, AF=%d, nFlagCus3A = 0x%02X\n", nSerialCh, pEn->bAE, pEn->bAWB, pEn->bAF, g_tIspMidHandler.nFlagCus3A[nSerialCh]);
    }

    return 0;
}

inline int CameraIsp_GetStatusCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn)
{
    IspMidChData_t *pChData = (nSerialCh < 32) ? g_tIspMidHandler.pChData[nSerialCh] : NULL;

    if ((nSerialCh >= 32) || !pChData)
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
    IspMidChData_t *pChData = (nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    SensorI2cParam tParam;

    if ((nCh >= 32) || !pChData || !IspMid_IsSensorBindExist(pChData->nSensorID))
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
    IspMidChData_t *pChData = (nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    SensorI2cParam tParam;

    if ((nCh >= 32) || !pChData || !IspMid_IsSensorBindExist(pChData->nSensorID))
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    memcpy(&tParam, ptI2cParam, sizeof(SensorI2cParam));
    DrvSensorI2cWrite(pChData->nSensorID, &tParam);

    return 0;
}

static IspFrameMetaData_t tIspFrameMetaDataPool[16];
static IspFramePtsData_t tIspFramePtsData[16];
static unsigned int nIspFramePtsDataIndex;

int CameraIsp_GetFrameMetaDataInfo(u32 nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo)
{
    u16 u16PtsDataIndex;
    int bRet = -1;

    if ((nSerialCh >= 32) || !ptFrameMetaInfo)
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

inline int CameraIsp_Resume(void)
{
    return DrvIsp_Resume();
}

int CameraCheckExtWdma420(void)
{
    return DrvIsp_IsExtWdma420();
}

int CameraIspAssignMetadataBuffer(u32 nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer)
{
    int nRet = 0;
    IspMidChData_t *pChData;
    u8 u8WinIdx;
    unsigned int nCopySize = 0x1B00;
    MS_CAM_AF_ROI_MODE stAfRoiMode;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if (nSerialCh >= 32)
    {
        ISPMID_ERR("%s, ch:%u out-of-range!\n", __FUNCTION__, nSerialCh);
        nRet = -1;
        goto CameraIspAssignMetadataBuffer_End;
    }

    pChData = g_tIspMidHandler.pChData[nSerialCh];
    if (!pChData || !pstMetaBuffer)
    {
        ISPMID_ERR("[%s] pChData: %p, pstMetaBuffer: %p\n", __FUNCTION__, pChData, pstMetaBuffer);
        nRet = -1;
        goto CameraIspAssignMetadataBuffer_End;
    }

    pstMetaBuffer->MetadataType = 0;

    CameraGetAF_ROI_Mode(nSerialCh, &stAfRoiMode);
    pstMetaBuffer->eWinLayout = stAfRoiMode.mode;
    pstMetaBuffer->u16WinBlockNumX = 16;
    pstMetaBuffer->u16WinBlockNumY = stAfRoiMode.u32_vertical_block_number;

    for (u8WinIdx = 0; u8WinIdx < 16; u8WinIdx++)
    {
        CameraGetAFWindow(nSerialCh, (MS_CAM_AF_WIN *)&pstMetaBuffer->stWinPos[u8WinIdx], u8WinIdx);
    }

    if (pChData->tRefStatisticsBuf.pAF)
    {
        memcpy(pstMetaBuffer->MetaVal, pChData->tRefStatisticsBuf.pAF, nCopySize);
    }

CameraIspAssignMetadataBuffer_End:
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return nRet;
}

int CameraIspConfigAckTie1(u32 nSerialCh, u8 bEn)
{
    int nRet = 0;
    IspMidChData_t *pChData;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if (nSerialCh >= 32)
    {
        ISPMID_ERR("%s, ch:%u out-of-range!\n", __FUNCTION__, nSerialCh);
        nRet = -1;
        goto CameraIspConfigAckTie1_End;
    }

    pChData = g_tIspMidHandler.pChData[nSerialCh];
    if (!pChData)
    {
        ISPMID_ERR("[%s] pChData: %p\n", __FUNCTION__, pChData);
        nRet = -1;
        goto CameraIspConfigAckTie1_End;
    }

    pChData->tIspAttr.bForceIspSclAckEnable = bEn ? 1 : 0;
    if (!IspMid_IsFrameMode(pChData->eRunningMode))
        DrvIsp_ConfigAckTie1(hIsp, bEn ? 1 : 0);

CameraIspConfigAckTie1_End:
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return nRet;
}

inline void CameraIsp_TriggerFrameEvent(u32 nSerialCh, u32 nType)
{
    IspmidFrameEvent(nSerialCh, nType);
}

inline void CameraIsp_ConfigFrameEvent(u32 nSerialCh, u32 nBypassAlgo)
{
    IspmidConfigFrameEvent(nSerialCh, nBypassAlgo);
}

void CameraIsp_TriggerAlgoEvent(u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    IspmidAlgoEvent(nSerialCh, eType, bEn);
    CamOsPrintf("ISP AlgoEvent, Ch=%d, Type=%d, En=%d\n", nSerialCh, eType, bEn);
}

void CameraIsp_ReopenEvent(u32 nSerialCh)
{
    IspmidReopenEvent(nSerialCh);
    CamOsPrintf("ISP ReopenEvent, Ch=%d\n", nSerialCh);
}

int CameraISP_ImageGetResolution(u32 u32channel, u32 u32Node, u32 *pu32width, u32 *pu32height, u32 *pu32PixelDepth)
{
    IspMidChData_t *pChData;

    *pu32width = 0;
    *pu32height = 0;

    if (u32channel >= 32)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9685);
        return -1;
    }

    pChData = g_tIspMidHandler.pChData[u32channel];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9692);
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

    if (u32Channel >= 32)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9725);
        return -1;
    }

    pChData = g_tIspMidHandler.pChData[u32Channel];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9733);
        return -1;
    }

    *pu32IspImageStoreCounter = pChData->nIspImageStoreCounter & 0x7FFFFFFF;

    return 0;
}

inline void CameraISP_ImageStoreDoneProc(void *pData, void *pParam)
{
    IspMidChData_t *pChData = (IspMidChData_t *)pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9751);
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

    pChData = (nCh < 32) ? g_tIspMidHandler.pChData[nCh] : NULL;
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9778);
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
    IspMidChData_t *pChData = (u32Channel < 32) ? g_tIspMidHandler.pChData[u32Channel] : NULL;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    CameraRawStoreCfg_t tRawStoreCfg;

    if ((u32Channel >= 32) || !pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9811);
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
                ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9834);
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
                ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9854);
                ISPMID_ERR("Input w,h=%d,%d, Ch w,h=%d,%d\n", u32Width, u32Height, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);
                return -1;
            }

            if (DrvIsp_IsExtWdma420() && ((u32Node == eRawStoreNode_ISPOUT) || (u32Node == eRawStoreNode_ISP1OUT)) && DrvIsp_IsExtWdmaActEnable(hIsp))
            {
                ISPMID_ERR("[%s] DMA420 is NOT available!!!\n", __FUNCTION__);
                return -1;
            }
            break;
        default:
            break;
        }

        if ((u32Node != eRawStoreNode_P0HEAD) && (u32Node != eRawStoreNode_P1HEAD) && (u32Node != eRawStoreNode_WDMA_PIPE))
        {
            if (!(DrvIsp_IsExtWdma420() && (u32Node == eRawStoreNode_ISPOUT))
                && !(DrvIsp_IsExtWdma420() && (u32Node == eRawStoreNode_ISP1OUT)))
            {
                DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_OUT_DMA_DONE, CameraISP_ImageStoreDoneProc, pChData);
            }
        }

        if (DrvIsp_IsExtWdma420() && (u32Node == eRawStoreNode_ISPOUT) && (IspMid_IsFrameMode(pChData->eRunningMode) == 1))
        {
            pChData->bReqExtDmaFrmToolEn = 1;
            pChData->u32ExtDmaCapBufMiuAddr = u32PhysicalAddr;
        }
        else
        {
            memset(&tRawStoreCfg, 0, sizeof(CameraRawStoreCfg_t));

            u32PhysicalAddr = (u32PhysicalAddr + 0xF) & 0x7FFFFFF0;
            tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;

            tRawStoreCfg.nWidth = u32Width;
            tRawStoreCfg.nHeight = u32Height;

            tRawStoreCfg.nPhysAddr[0] = u32PhysicalAddr;
            tRawStoreCfg.nPhysAddr[1] = u32PhysicalAddr;

            tRawStoreCfg.nPitch[0] = u32Width << 1;
            tRawStoreCfg.nPitch[1] = u32Width << 1;
            tRawStoreCfg.nIsRawStoreAutoMode = 1;

            tRawStoreCfg.u16DmaEn = u32Enable;

            tRawStoreCfg.u16CropEn = u32Enable;

            tRawStoreCfg.tExtWdmaCrop.width = u32Width;
            tRawStoreCfg.tExtWdmaCrop.height = u32Height;
            CameraRawStore(u32Channel, u32Node, &tRawStoreCfg);
        }

        ISPMID_DBG("ISP ExtWDMA width:%d, height:%d, u32PhysicalAddr:0x%x\n", u32Width, u32Height, u32PhysicalAddr);
    }
    else
    {
        WDMA_PATH eExtWdmaPath;

        if ((DrvIsp_IsExtWdma2() || DrvIsp_IsExtWdma420()) && (u32Node == eRawStoreNode_P0TAIL))
        {
            CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
            DrvIsp_RawStorePipeDisable(hIsp, 0);
            DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
            if (g_tIspMidHandler.nCmdQBufMode)
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        }
        else
        {
            switch (u32Node)
            {
            case eRawStoreNode_P0HEAD:
                CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
                DrvIsp_RawStorePipeDisable(hIsp, 0);
                DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
                if (g_tIspMidHandler.nCmdQBufMode)
                    CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
                CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
                break;
            case eRawStoreNode_P0TAIL:
            case eRawStoreNode_ISPOUT:
            case eRawStoreNode_ISPOUT_BEFORE_YEE:
            case eRawStoreNode_RGBIR_IR_ONLY:
            case eRawStoreNode_ISP1OUT:
                if (u32Node == eRawStoreNode_ISPOUT)
                    eExtWdmaPath = ISP_WDMA_ISP_OUT;
                else if (u32Node == eRawStoreNode_ISP1OUT)
                    eExtWdmaPath = ISP_WDMA_ISP_OUT;
                else
                    eExtWdmaPath = ISP_WDMA_RGBIR_IN;

                DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_OUT_DMA_DONE, NULL, NULL);
                if (!IspMid_IsFrameMode(pChData->eRunningMode))
                    DrvIsp_ExtWdmaActDisable(hIsp, eExtWdmaPath, 1);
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

void CameraIsp_HdrPipeRdmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (IspMidChData_t *)pData;
    CameraRawStoreCfg_t tRawStoreCfg;
    CameraRawFetchCfg_t tRawFetchCfg;

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9977);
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
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 10033);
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
        ISPMID_INFO("\n[%s] Pipe1 RDMA 1st", __FUNCTION__);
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
            DrvIsp_RawFetchPitchAddrConfig(hIsp, 1, g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight, pChData->tIspAttr.eIspDataPrecision, g_tIspMidHandler.tP1Buf.nMiuAddr, 1, 1, g_tIspMidHandler.tP1Buf.nPitch, 0);
            DrvIsp_SetDebugFenceID(hIsp, 5, 0);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_RDMA1_DONE, NULL, NULL);
        ISPMID_INFO("\n[%s] Pipe1 RDMA DONE", __FUNCTION__);
        pChData->nIspImageStoreCounter++;
    }
    else
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return;
    }

    pChData->nIspImageStoreRdmaCounter++;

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
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 10119);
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
            ISPMID_INFO("\n[%s] Pipe1 WDMA 1st", __FUNCTION__);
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
        ISPMID_INFO("\n[%s] Pipe1 WDMA DONE", __FUNCTION__);
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

int CameraIsp_CaptureHdrPipeRawImage(u32 u32nChannel, u32 u32Enable, u32 u32PhysicalAddress, u32 u32Width, u32 u32Height, u32 u32PixelDepth)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (u32nChannel < 32) ? g_tIspMidHandler.pChData[u32nChannel] : NULL;

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode) || (IspMid_IsFrameMode(pChData->eRunningMode) == 1))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 10193);
        return -1;
    }

    if ((pChData->tIspAttr.tCrop.w != u32Width) || (pChData->tIspAttr.tCrop.h != u32Height) || (pChData->tIspAttr.eIspDataPrecision != u32PixelDepth))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 10199);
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
        ISPMID_DBG("Disable HDR P1 Raw capture[%d][%d]\n", pChData->nIspImageStoreCounter, pChData->nIspImageStoreRdmaCounter);
    }

    return 0;
}

void CameraIsp_CaptureRawDmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (IspMidChData_t *)pData;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 10242);
        return;
    }

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
    if (pChData->nIspImageStoreCounter)
    {
        DrvIsp_RawStorePipeDisable(hIsp, 0);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
        ISPMID_DBG("\n[%s] Pipe0 DONE", __FUNCTION__);
    }
    if (g_tIspMidHandler.nCmdQBufMode)
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);

    ISPMID_DBG("[R]");
    pChData->nIspImageStoreCounter++;

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

int CameraIsp_CaptureRawImage(u32 u32nChannel, u32 u32Pipe, u32 u32PhysicalAddress)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (u32nChannel < 32) ? g_tIspMidHandler.pChData[u32nChannel] : NULL;

    if (!pChData || !pChData->bChEnabled || (IspMid_IsFrameMode(pChData->eRunningMode) == 1))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 10279);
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

static inline void CameraCmdqBufModeRegWM(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBuf;
    u32 u32BufIndex;

    {
        IspMidChData_t *pChData = g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh];

        if (pChData && pChData->bChEnabled && pChData->uIspCmdqIndexModeEn
            && !CameraIspCmdqBuffer_IndexMode_GetSkipRegBank((uRiuAddr & 0xFFFFFF) >> 8))
        {
            if (CameraIspCmdqBuffer_IndexMode_RegWM(pChData, uRiuAddr, uVal, nMask) == 0)
                return;
        }
    }

    if (g_tIspMidHandler.hCmdQBufPoolHandler)
    {
        if (g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] < (g_tIspMidHandler.u32CmdQBufPoolMaxSize / sizeof(MHAL_CMDQ_MultiCmdBufMask_t)))
        {
            pCmdQBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr]);
            u32BufIndex = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
            pCmdQBuf[u32BufIndex].u32RegAddr = uRiuAddr;
            pCmdQBuf[u32BufIndex].u16RegValue = uVal;
            pCmdQBuf[u32BufIndex].u16Mask = nMask;
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr]++;
            g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 1;
        }
        else
        {
            ISPMID_ERR("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
        }
    }
}

static inline void CameraCmdqBufModeRegW(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pCmdQBuf;
    u32 u32BufIndex;

    {
        IspMidChData_t *pChData = g_tIspMidHandler.pChData[g_tIspMidHandler.nCurSerialCh];

        if (pChData && pChData->bChEnabled && pChData->uIspCmdqIndexModeEn
            && !CameraIspCmdqBuffer_IndexMode_GetSkipRegBank((uRiuAddr & 0xFFFFFF) >> 8))
        {
            if (CameraIspCmdqBuffer_IndexMode_RegWM(pChData, uRiuAddr, uVal, 0xFFFF) == 0)
                return;
        }
    }

    if (g_tIspMidHandler.hCmdQBufPoolHandler)
    {
        if (g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] < (g_tIspMidHandler.u32CmdQBufPoolMaxSize / sizeof(MHAL_CMDQ_MultiCmdBufMask_t)))
        {
            pCmdQBuf = (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr]);
            u32BufIndex = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
            pCmdQBuf[u32BufIndex].u32RegAddr = uRiuAddr;
            pCmdQBuf[u32BufIndex].u16RegValue = uVal;
            pCmdQBuf[u32BufIndex].u16Mask = 0xFFFF;
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr]++;
            g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 1;
        }
        else
        {
            ISPMID_ERR("[%s] CmdQ buffer write overflow!!!\n", __FUNCTION__);
        }
    }
}

static inline unsigned int CameraCmdqBufModeRegWMaskMulti(struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size)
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
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (eIspCmdqIfCbMode == E_ISP_CMDQIF_CB_NULL)
    {
        memset(&g_tIspMidHandler.tIspCmdQ, 0, sizeof(IspCmdqIf_t));
        DrvIsp_ChangeCmdqIF(hIsp, NULL);
    }
    else if (eIspCmdqIfCbMode == E_ISP_CMDQIF_CB_CMDQ_MODE)
    {
        g_tIspMidHandler.tIspCmdQ.RegW = CameraCmdqRegW;
        g_tIspMidHandler.tIspCmdQ.RegWM = CameraCmdqRegWM;
        g_tIspMidHandler.tIspCmdQ.RegWMaskMulti = CameraCmdqRegWMaskMulti;
        g_tIspMidHandler.tIspCmdQ.RegPollWait = CameraCmdqPollWait;
        g_tIspMidHandler.tIspCmdQ.CmdDelay = CameraCmdqCmdDelay;
        DrvIsp_ChangeCmdqIF(hIsp, &g_tIspMidHandler.tIspCmdQ);
    }
    else
    {
        g_tIspMidHandler.tIspCmdQ.RegW = CameraCmdqBufModeRegW;
        g_tIspMidHandler.tIspCmdQ.RegWM = CameraCmdqBufModeRegWM;
        g_tIspMidHandler.tIspCmdQ.RegWMaskMulti = CameraCmdqBufModeRegWMaskMulti;
        g_tIspMidHandler.tIspCmdQ.RegPollWait = NULL;
        g_tIspMidHandler.tIspCmdQ.CmdDelay = NULL;
        DrvIsp_ChangeCmdqIF(hIsp, &g_tIspMidHandler.tIspCmdQ);
    }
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

inline int CameraCmdqGetCmdqService(void)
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

inline void CameraCmdqReleaseCmdqService(void)
{
    if (g_tIspMidHandler.pLocalMhalCmdQ)
    {
        MHAL_CMDQ_ReleaseSysCmdqService(g_IspLoaclMhalCmdqAvailableID);
        MHAL_CMDQ_ReleaseId(g_IspLoaclMhalCmdqAvailableID);
        g_tIspMidHandler.pLocalMhalCmdQ = NULL;
        g_IspLoaclMhalCmdqAvailableID = -1;
    }
}

inline int CameraIspCmdqBuffer_IndexMode_Init(void *ptMemAlloc, IspMidChData_t *pChData)
{
    if (!pChData || !IspMid_IsFrameMode(pChData->eRunningMode))
        return -1;

    pChData->uIspCmdqIdxDirectFrameCounter = 0;

    if (pChData->ptIspCmdqIdxBankRegTable == NULL)
    {
        u32 uTempAlignSize = 0x50 * 0x80 * sizeof(u32);

        pChData->ptIspCmdqIdxBankRegTable = (u32 *)CamOsMemAlloc(uTempAlignSize);
        if (pChData->ptIspCmdqIdxBankRegTable)
        {
            memset(pChData->ptIspCmdqIdxBankRegTable, 0, uTempAlignSize);
        }
    }

    if (pChData->ptIspCmdqIdxDirectTable == NULL)
    {
        CamOsRet_e eRet = CAM_OS_OK;
        char szMemName[16] = {0};
        void *_pVirtPtr = NULL;
        void *_pPhysPtr = NULL;
        void *_pMiuPtr = NULL;

        pChData->uIspCmdqIdxDirectTableIndex = 0;
        pChData->uIspCmdqIdxDirectTableSize = 3000 * sizeof(IspCmdqIdxDirectTable_t);

        if (ptMemAlloc)
        {
            if (CameraAllocDmaBuffer(pChData->nDevId, ptMemAlloc, "ISP_IDX_CMDQ", 3000 * sizeof(IspCmdqIdxDirectTable_t), (u32 *)&_pPhysPtr, (u32 *)&_pVirtPtr, (u32 *)&_pMiuPtr, 1))
            {
                eRet = CAM_OS_FAIL;
            }
            pChData->bIspCmdqIdxTableIsMI = 2;
        }
        else
        {
            CamOsSnprintf(szMemName, sizeof(szMemName), "IspCmdqIdx%.2d", pChData->nIspChWdmaID);
            eRet = CamOsDirectMemAlloc(szMemName, pChData->uIspCmdqIdxDirectTableSize, &_pVirtPtr, &_pPhysPtr, &_pMiuPtr);
            pChData->bIspCmdqIdxTableIsMI = 0;
        }

        if ((eRet == CAM_OS_OK) && _pVirtPtr && _pPhysPtr && _pMiuPtr)
        {
            pChData->pIspCmdqIdxTableVirtPtr = _pVirtPtr;
            pChData->pIspCmdqIdxTablePhysPtr = _pPhysPtr;
            pChData->pIspCmdqIdxTableMiuPtr = _pMiuPtr;
            pChData->ptIspCmdqIdxDirectTable = (IspCmdqIdxDirectTable_t *)_pVirtPtr;

            CamOsPrintf("\n[%s] Method=%d, Virt=0x%x, Phy=0x%x, Miu=0x%x, Size=%d, Name=%s.", __FUNCTION__, pChData->bIspCmdqIdxTableIsMI, (u32)_pVirtPtr, (u32)_pPhysPtr, (u32)_pMiuPtr, pChData->uIspCmdqIdxDirectTableSize, szMemName);
            memset(pChData->ptIspCmdqIdxDirectTable, 0, pChData->uIspCmdqIdxDirectTableSize);
        }
        else
        {
            CameraIspCmdqBuffer_IndexMode_DeInit(pChData);
            CamOsPrintf("\n[%s] Fail = %d, 0x%x, 0x%x, 0x%x, %s-xxx", __FUNCTION__, eRet, (u32)_pVirtPtr, (u32)_pPhysPtr, (u32)_pMiuPtr, szMemName);
        }
    }

    return 0;
}

int CameraIspCmdqBuffer_IndexMode_DeInit(IspMidChData_t *pChData)
{
    void *pTempAddr;

    CamOsPrintf("\n[%s] ---", __FUNCTION__);

    if (!pChData)
        return -1;

    if (pChData->ptIspCmdqIdxBankRegTable)
    {
        pTempAddr = pChData->ptIspCmdqIdxBankRegTable;
        pChData->ptIspCmdqIdxBankRegTable = NULL;
        CamOsMemRelease(pTempAddr);
    }

    if (pChData->ptIspCmdqIdxDirectTable)
    {
        pTempAddr = pChData->ptIspCmdqIdxDirectTable;
        pChData->ptIspCmdqIdxDirectTable = NULL;

        if (pChData->bIspCmdqIdxTableIsMI == 2)
            CameraFreeDmaBuffer(pChData->nDevId, (u32)pChData->pIspCmdqIdxTableMiuPtr, (u32)pChData->pIspCmdqIdxTableVirtPtr, pChData->uIspCmdqIdxDirectTableSize);
        else if (pChData->bIspCmdqIdxTableIsMI == 1)
            CamOsMemRelease(pTempAddr);
        else
            CamOsDirectMemRelease(pTempAddr, pChData->uIspCmdqIdxDirectTableSize);

        pChData->pIspCmdqIdxTableVirtPtr = NULL;
        pChData->pIspCmdqIdxTablePhysPtr = NULL;
        pChData->pIspCmdqIdxTableMiuPtr = NULL;
    }

    pChData->uIspCmdqIdxDirectTableIndex = 0;

    return 0;
}

inline int CameraIspCmdqBuffer_IndexMode_Enable(u32 uSerialCh, IspMidChData_t *pChData, u32 bEn)
{
    if (!pChData)
        return -1;

    if (!(g_nIspSkipFuncFlag & 0x1000) && pChData->ptIspCmdqIdxBankRegTable && pChData->ptIspCmdqIdxDirectTable)
    {
        pChData->uIspCmdqIndexModeEn = bEn;
        if (bEn)
            CameraIspCmdqBuffer_IndexMode_RegWM(pChData, 0x1302FA, 0xA500 | uSerialCh, 0xFFFF);
    }
    else
    {
        pChData->uIspCmdqIndexModeEn = 0;
    }

    return 0;
}

static inline u16 CameraIspCmdqBuffer_IndexMode_GetSkipRegBank(unsigned int uRegBank)
{
    return (uRegBank == 0x130D) ? 1 : 0;
}

int CameraIspCmdqBuffer_IndexMode_RegWM(IspMidChData_t *pChData, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask)
{
    if (!pChData)
        return -1;

    if (pChData->ptIspCmdqIdxBankRegTable && pChData->ptIspCmdqIdxDirectTable)
    {
        unsigned int uRegBank = (uRiuAddr >> 8) & 0xFFFF;
        unsigned int uRegIndex = (uRiuAddr & 0xFF) >> 1;
        unsigned int uTempRegTableOffset;

        if (((uRegBank & 0xFF00) != 0x1300) || ((uRegBank & 0xFF) >= 0x50))
            return -1;

        uTempRegTableOffset = (uRegBank & 0xFF) * 0x80 + uRegIndex;

        if (pChData->ptIspCmdqIdxBankRegTable[uTempRegTableOffset] == 0)
        {
            pChData->ptIspCmdqIdxDirectTable[pChData->uIspCmdqIdxDirectTableIndex].u32RegAddr = 0x10000000 | (uRegBank << 7) | uRegIndex;
            pChData->ptIspCmdqIdxDirectTable[pChData->uIspCmdqIdxDirectTableIndex].u16RegValue = uVal;
            pChData->ptIspCmdqIdxDirectTable[pChData->uIspCmdqIdxDirectTableIndex].u16RegMask = ~nMask;
            pChData->ptIspCmdqIdxBankRegTable[uTempRegTableOffset] = 0x80000000 | pChData->uIspCmdqIdxDirectTableIndex;
            pChData->uIspCmdqIdxDirectTableIndex++;
        }
        else
        {
            u32 uTempDirectTableIndex = pChData->ptIspCmdqIdxBankRegTable[uTempRegTableOffset] & 0x7FFFFFFF;
            u16 uOrgVal = pChData->ptIspCmdqIdxDirectTable[uTempDirectTableIndex].u16RegValue & ~pChData->ptIspCmdqIdxDirectTable[uTempDirectTableIndex].u16RegMask;

            pChData->ptIspCmdqIdxDirectTable[uTempDirectTableIndex].u16RegValue = (uVal & nMask) | (uOrgVal & ~nMask);
            pChData->ptIspCmdqIdxDirectTable[uTempDirectTableIndex].u16RegMask &= ~nMask;
        }
    }

    return 0;
}

inline void CameraIspCmdqBuffer_IndexMode_KickoffSlave(MHAL_CMDQ_CmdqInterface_t *pMasterCmdqIF, IspMidChData_t *pChData)
{
    static u16 uTempFenceCounter;

    if (pChData->uIspCmdqIndexModeEn)
    {
        static u16 uTempCheckFlag = 0x5A5A;

        uTempCheckFlag = ~uTempCheckFlag;
        CameraIspCmdqBuffer_IndexMode_RegWM(pChData, 0x1302FC, uTempCheckFlag, 0xFFFF);
        CameraIspCmdqBuffer_IndexMode_RegWM(pChData, 0x1302FE, ++uTempFenceCounter, 0xFFFF);
        CameraIspCmdqBuffer_IndexMode_RegWM(pChData, 0x1302F8, ~uTempCheckFlag, 0xFFFF);

        if (g_tIspMidHandler.pIspIndexModeMhalCmdQ && pChData->uIspCmdqIdxDirectTableIndex && pChData->pIspCmdqIdxTableVirtPtr && pChData->pIspCmdqIdxTablePhysPtr)
        {
            u32 uTempPhysAddr = (u32)pChData->pIspCmdqIdxTablePhysPtr;

            if (pChData->bIspCmdqIdxTableIsMI == 2)
            {
                uTempPhysAddr += 0x20000000;
                g_tIspMidHandler.tMemAlloc.flush_cache(pChData->pIspCmdqIdxTableVirtPtr, pChData->uIspCmdqIdxDirectTableSize);
            }
            else if (pChData->bIspCmdqIdxTableIsMI == 1)
            {
                uTempPhysAddr += 0x20000000;
                CamOsMemFlush(pChData->pIspCmdqIdxTableVirtPtr, pChData->uIspCmdqIdxDirectTableSize);
            }
            else
            {
                CamOsMiuPipeFlush();
            }

            MHAL_CMDQ_HostControlSlave(pMasterCmdqIF, (MS_U32)pChData->pIspCmdqIdxTableVirtPtr, uTempPhysAddr, pChData->uIspCmdqIdxDirectTableIndex, g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID);
        }
    }
}

inline void CameraIspCmdqBuffer_IndexMode_WaitSlave(MHAL_CMDQ_CmdqInterface_t *pMasterCmdqIF, IspMidChData_t *pChData)
{
    if (pChData->uIspCmdqIndexModeEn && g_tIspMidHandler.pIspIndexModeMhalCmdQ && pChData->uIspCmdqIdxDirectTableIndex)
    {
        MHAL_CMDQ_HostAddWaitSlaveIdle(pMasterCmdqIF, g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID);
    }
}

void CameraIspCmdqBufffer_IndexMode_Dump(u32 uSerialCh)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[uSerialCh];

    if (pChData && pChData->bChEnabled)
    {
        int i;

        CamOsPrintf("\n[%s] Counter = %d =========", __FUNCTION__, pChData->uIspCmdqIdxDirectTableIndex);
        for (i = 0; i < pChData->uIspCmdqIdxDirectTableIndex; i++)
        {
            CamOsPrintf("\n[%d] 0x%x 0x%x 0x%x", i, pChData->ptIspCmdqIdxDirectTable[i].u32RegAddr, pChData->ptIspCmdqIdxDirectTable[i].u16RegValue, pChData->ptIspCmdqIdxDirectTable[i].u16RegMask);
        }
    }
}

inline int CameraIspCmdqBuffer_IndexMode_GetService(void)
{
    int sRet = 0;

    if (g_tIspMidHandler.pIspIndexModeMhalCmdQ == NULL)
    {
        g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID = MHAL_CMDQ_GetFreeId();
        if (g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID >= 0)
        {
            g_tIspMidHandler.pIspIndexModeMhalCmdQ = MHAL_CMDQ_GetSysCmdqServiceBufferDirectMode(g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID, 0);
            if (g_tIspMidHandler.pIspIndexModeMhalCmdQ == NULL)
            {
                MHAL_CMDQ_ReleaseId(g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID);
                g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID = -1;
            }
        }

        if (g_tIspMidHandler.pIspIndexModeMhalCmdQ == NULL)
        {
            ISPMID_DBG("[IndexModeCmdQ FAIL] ID = %d, CmdQHnd = 0x%x\n", g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID, (u32)g_tIspMidHandler.pIspIndexModeMhalCmdQ);
            return -1;
        }

        ISPMID_DBG("IndexMode CmdQ Free ID = %d, IspIndexModeCmdQHnd = 0x%x\n", g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID, (u32)g_tIspMidHandler.pIspIndexModeMhalCmdQ);
    }

    return sRet;
}

inline void CameraIspCmdqBuffer_IndexMode_ReleaseService(void)
{
    if (g_tIspMidHandler.pIspIndexModeMhalCmdQ)
    {
        g_tIspMidHandler.pIspIndexModeMhalCmdQ->MHAL_CMDQ_CmdqResetEngine(g_tIspMidHandler.pIspIndexModeMhalCmdQ);
        MHAL_CMDQ_ReleaseSysCmdqServiceBufferDirectMode(g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID);
        g_tIspMidHandler.pIspIndexModeMhalCmdQ = NULL;
        if (g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID >= 0)
        {
            MHAL_CMDQ_ReleaseId(g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID);
            g_tIspMidHandler.nIspIndexModeMhalCmdqAvailableID = -1;
        }
    }
}

int CameraIspCmdqBuffer_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
    u32 nPhysAddr = 0;
    u32 nVirtAddr = 0;
    u32 nMiuAddr = 0;
    u16 u16CmdQBuffNum = 2;
    u32 nReqSize;
    u8 u8CacheEn = 1;
    u32 u32CmdQBufferSize;
    u32 i;

    if (!pOpenAttr || !pChData)
        return -1;

    CameraIspCmdqBuffer_IndexMode_Init(pOpenAttr->ptMemAlloc, pChData);

    if (g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr || g_tIspMidHandler.hCmdQBufPoolHandler)
        return -1;

    u32CmdQBufferSize = DrvIsp_GetCmdqBuffSizePerFrame();
    nReqSize = u32CmdQBufferSize * u16CmdQBuffNum;

    if (CameraAllocDmaBuffer(pChData->nDevId, pOpenAttr->ptMemAlloc, "ISP_CMDQ", nReqSize, &nPhysAddr, &nVirtAddr, &nMiuAddr, u8CacheEn) == 0)
    {
        memset((void *)nVirtAddr, 0, nReqSize);

        g_tIspMidHandler.tCmdQBufPoolInfo.nVirt = nVirtAddr;
        g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr = nMiuAddr;
        g_tIspMidHandler.tCmdQBufPoolInfo.nPhysAddr = nPhysAddr;
        g_tIspMidHandler.tCmdQBufPoolInfo.nBufSize = nReqSize;
        g_tIspMidHandler.tCmdQBufPoolInfo.nWidth = 0;
        g_tIspMidHandler.tCmdQBufPoolInfo.nHeight = 0;
        g_tIspMidHandler.tCmdQBufPoolInfo.nPitch = 0;

        g_tIspMidHandler.hCmdQBufPoolHandler = BufPoolInit(u16CmdQBuffNum, u32CmdQBufferSize, nPhysAddr, nVirtAddr, nMiuAddr);
        if (g_tIspMidHandler.hCmdQBufPoolHandler)
        {
            g_tIspMidHandler.u32CmdQBufPoolMaxSize = u32CmdQBufferSize;
            g_tIspMidHandler.u32CmdQBufWritePtr = 1;

            for (i = 0; i < u16CmdQBuffNum; i++)
            {
                g_tIspMidHandler.hRefCmdQBufHandler[i] = BufPoolGet(g_tIspMidHandler.hCmdQBufPoolHandler);
                g_tIspMidHandler.bCmdQBufdirty[i] = 0;
                g_tIspMidHandler.u32RefCmdQWriteBufIndex[i] = 0;
                ISPMID_INFO("[%s]WrPtr:%d, Ref:0x%x, BufVir:0x%x\n", __FUNCTION__, i, (u32)g_tIspMidHandler.hRefCmdQBufHandler[i], BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[i]));
            }
        }
        else
        {
            g_tIspMidHandler.hCmdQBufPoolHandler = NULL;
            CamOsPanic("CameraIspCmdqBuffer_Init Fail by BufPoolInit is NULL; BUG_ON(1)");
            return -1;
        }
    }
    else
    {
        memset(&g_tIspMidHandler.tCmdQBufPoolInfo, 0, sizeof(g_tIspMidHandler.tCmdQBufPoolInfo));
        CamOsPanic("CameraIspCmdqBuffer_Init Fail by Memory allocate is FAIL; BUG_ON(1)");
        return -1;
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

        DrvIsp_ForceCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE, 0);
        DrvIsp_ForceCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE, 0);
        DrvIsp_ClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
        DrvIsp_ClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE);
        DrvIsp_MaskCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE, 0);
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        CameraChangeMhalCmdqIF(NULL, 1);
        CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
        gu16CmdIspIdleFenceId = 0;
        gu16CmdIspDmaFenceId = 0;
        ISPMID_INFO("====== [%s] SUCCESS ======\n\n", __FUNCTION__);
    }

    return 0;
}

inline int CameraIspCmdqBuffer_DeInit(IspMidChData_t *pChData)
{
    if (!pChData)
        return -1;

    CameraIspCmdqBuffer_IndexMode_DeInit(pChData);

    if (g_tIspMidHandler.hCmdQBufPoolHandler)
    {
        BufPoolRelease(g_tIspMidHandler.hCmdQBufPoolHandler);
        g_tIspMidHandler.hCmdQBufPoolHandler = NULL;
    }

    if (g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr)
    {
        CameraFreeDmaBuffer(pChData->nDevId, g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr, g_tIspMidHandler.tCmdQBufPoolInfo.nVirt, g_tIspMidHandler.tCmdQBufPoolInfo.nBufSize);
        memset(&g_tIspMidHandler.tCmdQBufPoolInfo, 0, sizeof(g_tIspMidHandler.tCmdQBufPoolInfo));
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

        DrvIsp_ForceCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE, 0);
        DrvIsp_ForceCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE, 0);
        DrvIsp_ClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
        DrvIsp_ClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE);
        DrvIsp_MaskCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE, 1);
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        CameraChangeMhalCmdqIF(NULL, 0);
        CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
        ISPMID_INFO("\n====== [%s] SUCCESS ======\n", __FUNCTION__);
    }

    return 0;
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
    if (!pChData || !g_tIspMidHandler.hCmdQBufPoolHandler)
        return -1;

    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        if (g_tIspMidHandler.pLocalMhalCmdQ)
        {
            ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
            MHAL_CMDQ_CmdqInterface_t *pCmdqIFOld = g_tIspMidHandler.pCurMhalCmdQ;
            MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler.pLocalMhalCmdQ;
            s32 s32LastBufIndex = g_tIspMidHandler.u32CmdQBufWritePtr;
            u16 u16CurFence;

            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIF;
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);

            DrvIsp_ClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
            CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_IDLE);
            DrvIsp_ClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_IDLE);
            DrvIsp_MaskCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_DMA420_DONE, 0);

            pCmdqIF->MHAL_CMDQ_WriteRegCmdqMaskMulti(pCmdqIF, (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[s32LastBufIndex]), g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex]);

            DrvIsp_SetDebugFenceID(hIsp, 2, ++gu16CmdIspIdleFenceId);
            pCmdqIF->MHAL_CMDQ_KickOffCmdq(pCmdqIF);
            u16CurFence = DrvIsp_GetDebugFenceID(hIsp, 2);

            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;

            g_tIspMidHandler.bCmdQBufdirty[s32LastBufIndex] = 0;
            ISPMID_INFO("[ISP][%d]WrSize = %d, F0: (%u , %u), diff=%u\n", s32LastBufIndex, g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex], gu16CmdIspIdleFenceId, u16CurFence, gu16CmdIspIdleFenceId - u16CurFence);
            g_tIspMidHandler.u32CmdQBufMaxWrSize = (g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex] > g_tIspMidHandler.u32CmdQBufMaxWrSize) ? g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex] : g_tIspMidHandler.u32CmdQBufMaxWrSize;
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex] = 0;
        }
        else
        {
            g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 1;
            g_tIspMidHandler.bCmdQBufdirty[(g_tIspMidHandler.u32CmdQBufWritePtr + 1) % 2] = 0;
            ISPMID_INFO("Dirty->[%d]\n", g_tIspMidHandler.u32CmdQBufWritePtr);
            g_tIspMidHandler.u32CmdQBufMaxWrSize = (g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] > g_tIspMidHandler.u32CmdQBufMaxWrSize) ? g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] : g_tIspMidHandler.u32CmdQBufMaxWrSize;
        }
    }
    else
    {
        MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
        s32 s32BufIndex = g_tIspMidHandler.u32CmdQBufWritePtr;

        CameraIspCmdqBuffer_IndexMode_KickoffSlave(pCmdqIF, pChData);

        if (g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32BufIndex])
        {
            pCmdqIF->MHAL_CMDQ_WriteRegCmdqMaskMulti(pCmdqIF, (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[s32BufIndex]), g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32BufIndex]);
        }

        CameraIspCmdqBuffer_IndexMode_WaitSlave(pCmdqIF, pChData);

        g_tIspMidHandler.bCmdQBufdirty[s32BufIndex] = 0;
        g_tIspMidHandler.u32CmdQBufMaxWrSize = (g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32BufIndex] > g_tIspMidHandler.u32CmdQBufMaxWrSize) ? g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32BufIndex] : g_tIspMidHandler.u32CmdQBufMaxWrSize;
        g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32BufIndex] = 0;
    }

    return 0;
}

inline int CameraIspCmdqBuffer_Process(IspMidChData_t *pChData)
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
    u32 nCh;

    memset(&g_tIspMidHandler, 0, sizeof(IspMidHandle_t));

    CamOsMutexInit(&g_tIspMidHandler.tGlobalLock);
    g_Ispmid_globallock_Inited = 1;

    g_tIspMidHandler.tMemAlloc.alloc = CameraMemAlloc;
    g_tIspMidHandler.tMemAlloc.free = CameraMemFree;
    g_tIspMidHandler.tMemAlloc.map = CameraMemMap;
    g_tIspMidHandler.tMemAlloc.unmap = CameraMemUnmap;
    g_tIspMidHandler.tMemAlloc.flush_cache = CameraFlushCache;

    for (nCh = 0; nCh < 32; nCh++)
    {
        g_tIspMidHandler.nCtrlFlag[nCh] = 0x7F;
    }

    {
        ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

        g_tIspMidHandler.hProcFrameQueue = IspFrameCtxtRingBufCreate(sizeof(ProcFrameInfo_t), 0x100);
        IspMidThreadWqInit(&g_tIspMidHandler.tSensorWorkQ);

        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_OUT_DMA_DONE, NULL, NULL);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_RDMA1_DONE, NULL, NULL);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, NULL, NULL);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA0_DONE, NULL, NULL);
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA1_DONE, NULL, NULL);

        DrvIsp_PowerOff(hIsp, 0);
    }

    _IspMid_ReadChipInfo();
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

    if ((nCurChDataOpenedCounter == 0) || (nCurChDataOpenedCounter > 32))
    {
        return 0;
    }

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "Build Info\t: [%s] [%s]\n", __DATE__, __TIME__);
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "ChipRev: %d, Bus: %d, ResId: %d\n", g_ChipInfo.u32ChipRevision, g_ChipInfo.tDramInfo.nBusWidth, g_ChipInfo.u16ResolutionId);
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "Total ISP process channel num : %d\n", nCurChDataOpenedCounter);
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " =============================================================================================================\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "  Ch  InW  InH Mod HDR 3DNR Rot Fmt BayID RGBIR SnrID ShDly GnDly ShDiff GnDiff CtrlFlag Cus3A  nFrmCnt MaxUse\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " -------------------------------------------------------------------------------------------------------------\n");

    for (nCh = 0; nCh < 32; nCh++)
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

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "\n =====================================================================================================================================================\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "  Ch fps   VifCnt(done)  MetaFID(done)   CtxCnt  IQFsCnt(Lost)  IQFeCnt(Lost)  FDIrqCnt Time(SW) Time(HW)  FenceID MLost  Stats_Buf_Put  Stats_Buf_Get\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " -----------------------------------------------------------------------------------------------------------------------------------------------------\n");

    for (nCh = 0; nCh < 32; nCh++)
    {
        IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

        if (pChData && pChData->bChEnabled && pChData->tIspAttr.bIsFrameMode)
        {
            pInfo = &pChData->tDbgInfo;
            iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled,
                                     "  %2d  %2d %8lld(%4d) %8lld(%4d) %8d %8d(%4d) %8d(%4d)  %8d     %4d    %5d %8d  %4d  %13d  %13d\n",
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
                                     pInfo->nStatistBufGetCnt,
                                     pInfo->nStatistBufPutCnt);
        }
    }

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, " =====================================================================================================================================================\n");

    iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "MaxCmdQWr\t: %d\n", g_tIspMidHandler.u32CmdQBufMaxWrSize);

    if (g_tIspMidHandler.pChData[0] && !g_tIspMidHandler.pChData[0]->tIspAttr.bIsFrameMode)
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
        iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "nFDLastRdmaFenceID(Done): %u; FD_FrameCounter: %u\n", (u16)g_tIspMidHandler.nFDLastRdmaFenceID, g_tIspMidHandler.nFrameDoneProcFrameModeCounter);
    }

    if (g_tIspMidHandler.pChData[0])
    {
        pInfo = &g_tIspMidHandler.pChData[0]->tDbgInfo;
        iFilled += CamOsSnprintf(sStr + iFilled, nMaxLen - iFilled, "AWB\t\t: R=%u, GR=%u, GB=%u, B=%u \n", pInfo->nAwbR, pInfo->nAwbGR, pInfo->nAwbGB, pInfo->nAwbB);
    }

    sStr[iFilled] = 0;

    return iFilled;
}

inline void CameraDebugSetSensorFPS(int nCh, unsigned int nFps)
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

    for (nTempSerialCh = 0; nTempSerialCh < 32; nTempSerialCh++)
    {
        if (g_tIspMidHandler.pChData[nTempSerialCh] && g_tIspMidHandler.pChData[nTempSerialCh]->bChEnabled)
            nTempCounter++;
    }

    return nTempCounter;
}

inline unsigned int CameraIsp_GetVifChBySensorId(unsigned int nSensorId)
{
    if (g_nIspSkipFuncFlag & 0x1)
        return 0;

    if (IspMid_IsSensorBindExist(nSensorId))
    {
        u8 nVifCh = 0, nDevID = 0, nGroupID = 0;

        DrvVif_SNRPad2GroupID(nSensorId, &nGroupID, NULL);
        DrvVif_Group2DevID(nGroupID, &nDevID);
        DrvVif_Dev2ChnID(nDevID, &nVifCh);
        return nVifCh;
    }

    return -1;
}

inline unsigned int CameraIsp_GetMappingVifCh(IspMidChData_t *pChData)
{
    if (pChData)
    {
        if (pChData->nIspChWdmaID != -1)
            return pChData->nIspChWdmaID;
        else
            return CameraIsp_GetVifChBySensorId(pChData->nSensorID);
    }

    return -1;
}

inline unsigned int CameraIsp_GetVifHdrChOffset(void)
{
    return DrvIsp_Vif_GetHdrChOffset();
}

inline unsigned int CameraIsp_VifCh2IspPipe(unsigned int nVifCh, IspMidChData_t *pChData)
{
    if (pChData && IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && !IspMid_IsFrameMode(pChData->eRunningMode))
        return DrvIsp_GetYuvPipeId();

    return 0;
}

int CameraIsp_CheckOpenAttrParamValid(CameraOpenAttr_t *pOpenAttr)
{
    int nRet = 0;
    u32 nLimitWidth = 0;

    if (pOpenAttr->nSerialCh >= 32)
    {
        nRet = -1;
    }

    if (IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
    {
        pOpenAttr->n3DNRLevel = 0;
    }

    pOpenAttr->n3DNRLevel = (pOpenAttr->n3DNRLevel > 2) ? 2 : pOpenAttr->n3DNRLevel;

    if (!DrvIsp_CheckLineBufferCapability(pOpenAttr->nCropWidth, &nLimitWidth))
    {
        ISPMID_ERR("[%s] Crop Width(%d) can't be larger than maximum line buffer width(%d)\n", __FUNCTION__, pOpenAttr->nCropWidth, nLimitWidth);
        nRet = -1;
    }

    if (!DrvIsp_CheckRotationCapability(pOpenAttr->eRotationType))
    {
        ISPMID_ERR("[%s] Can't support rotation type: %d\n", __FUNCTION__, pOpenAttr->eRotationType);
        nRet = -1;
    }

    if (DrvIsp_RotEngineIsEnable(pOpenAttr->eRotationType) && (pOpenAttr->n3DNRLevel == 0))
    {
        ISPMID_ERR("[%s] 3DNR level must be larger than 0 while rotation enable. n3DNRLevel = %d, eRotationType = %d\n", __FUNCTION__, pOpenAttr->n3DNRLevel, pOpenAttr->eRotationType);
        nRet = -1;
    }

    if (!DrvIsp_CheckHdrCapability() && IspMid_IsEnableHdrPipe(pOpenAttr->eMode))
    {
        ISPMID_ERR("[%s] Can't support HDR mode, eMode = %d\n", __FUNCTION__, pOpenAttr->eMode);
        nRet = -1;
    }

    if ((pOpenAttr->eHdrType == eCameraHDRType_EMB) && IspMid_IsEnableHdrPipe(pOpenAttr->eMode))
    {
        ISPMID_ERR("[%s] HDR embedded type must be run non-HDR mode only. eHdrType = %d, eMode = %d\n", __FUNCTION__, pOpenAttr->eHdrType, pOpenAttr->eMode);
        nRet = -1;
    }

    return nRet;
}

inline void CameraIspFPGA_LoadRegister(CameraOpenAttr_t *pOpenAttr)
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
    u32 u32SnrGainMaxInfo = 0;
    u32 u32IspGainMax;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!pOpenAttr)
    {
        return -1;
    }

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if (CameraIsp_CheckChipCapability(pOpenAttr) != 1)
    {
        ISPMID_ERR("[%s] !!! ISP Resolution Capability FAIL!!! (W,H) = (%d, %d)\n", __FUNCTION__, pOpenAttr->nCropWidth, pOpenAttr->nCropHeight);
        nRet = -1;
        goto MhalCameraOpen_Unlock;
    }

    if (!hIsp)
    {
        nRet = -1;
        goto MhalCameraOpen_Unlock;
    }

    nRet = CameraIsp_CheckOpenAttrParamValid(pOpenAttr);
    if (nRet)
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

    if (!IspMid_IsFrameMode(pOpenAttr->eMode) || (nPreChDataOpenedCounter == 0))
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        CameraChangeMhalCmdqIF(NULL, 0);
        CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    }

    if (pChData->bChEnabled && (pChData->tIspAttr.bIsDomainYUV != IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL)) && IspMid_IsFrameMode(pChData->eRunningMode))
    {
        _MhalCameraInsideClose(pOpenAttr->nSerialCh);

        pChData->nDevId = 0;
        pChData->nSensorID = pOpenAttr->nSensorID;
    }

    pChData->nIspChWdmaID = pOpenAttr->nWdmaID;

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

    if (IspMid_IsSensorBindExist(pChData->nSensorID))
    {
        if (DrvSensorGetPlaneInfoByChn(nVifCh, &pChData->tSrInfo)
            || DrvSensorGetShutterInfo(nVifCh, &tSnrShutterInfo)
            || DrvSensorGetAEMinMaxGain(nVifCh, &u32SnrGainMinInfo, &u32SnrGainMaxInfo))
        {
            ISPMID_DBG("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!");
            ISPMID_DBG("%s, line:%d DrvSensorGetXXX error!\n", __FUNCTION__, 12088);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }
    }
    else
    {
        memset(&pChData->tSrInfo, 0, sizeof(SensorPlaneInfo_t));
    }

    if (g_nIspSkipFuncFlag & 0x4)
    {
        pOpenAttr->u8ForceIspSclAckEnable = 1;
    }

    if (!IspMid_IsFrameMode(pOpenAttr->eMode))
    {
        if (!(DrvIsp_Vif_GetInputMask(hIsp) & 0x1) || (!(DrvIsp_Vif_GetInputMask(hIsp) & 0x2) && IspMid_IsHdrType(pOpenAttr->eHdrType)))
        {
            ISPMID_DBG("\n ------[%s] Warning : VifMask config may NOT correct !!!!!! ------\n", __FUNCTION__);
        }
    }

    ISPMID_DBG("\n===== [%s] begin ===== VifMask : %x\n", __FUNCTION__, DrvIsp_Vif_GetInputMask(hIsp));
    ISPMID_DBG("DevId = %d, Ch= %d, SNR ID: 0x%x, VifCh = 0x%x, WdmaID = 0x%x, PreOpen = %d\n", pOpenAttr->nDevId, pOpenAttr->nSerialCh, pOpenAttr->nSensorID, nVifCh, pOpenAttr->nWdmaID, nPreChDataOpenedCounter);
    ISPMID_DBG("3DNR = %d, Rotation = %d, AckTie : %d\n", pOpenAttr->n3DNRLevel, pOpenAttr->eRotationType, pOpenAttr->u8ForceIspSclAckEnable);
    ISPMID_DBG("(W, H): (%d, %d)\n", pOpenAttr->nCropWidth, pOpenAttr->nCropHeight);
    ISPMID_DBG("PixelFmt: %d, BayerID: %d, YuvOrder: %d\n", pOpenAttr->ePixelFmt, pOpenAttr->eBayerID, pOpenAttr->eYuvOrder);
    ISPMID_DBG("Mode: %d, HdrType: %d\n", pOpenAttr->eMode, pOpenAttr->eHdrType);
    ISPMID_DBG("Open IMI: %d, Addr = 0x%x\n", pOpenAttr->nEnIspHdrIMI, pOpenAttr->nHdrBufAddrByMI);
    ISPMID_DBG("MidHand=0x%x, SnrWQ=0x%x\n", (u32)&g_tIspMidHandler, (u32)&g_tIspMidHandler.tSensorWorkQ);
    ISPMID_DBG("CMDQ FRAME=%d\n", 2);

    CameraIspCmdqBuffer_IndexMode_GetService();

    if (!IspMid_IsFrameMode(pOpenAttr->eMode))
    {
        DrvIsp_SetIspInputMask(hIsp, 0, 1, 0);
        DrvIsp_SetIspInputMask(hIsp, 1, 1, 0);
    }

    if (pChData->bChEnabled)
    {
        ISPMID_DBG("=== Reopen ch[%d] ===\n", pOpenAttr->nSerialCh);

        CameraIsp_Sync3aRefreshFrameStatsInfo(pChData);

        if (!CameraIsp_VifCh2IspPipe(nVifCh, pChData))
        {
            if (!IspMid_IsFrameMode(pChData->eRunningMode))
            {
                CameraIspCmdqBuffer_CleanCmdq();
                CameraIspCmdqBuffer_DeInit(pChData);
                CameraIsp_HdrPipeDeInit(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);
            }
            else if (pChData->tDbgInfo.nStatistBufGetCnt != pChData->tDbgInfo.nStatistBufPutCnt)
            {
                FrameDoneProcFrameMode(NULL, 0);
                CamOsPrintf("\n------======[Isp_CameraOpen] Warning: Ch:%d process is NOT finished======------", pOpenAttr->nSerialCh);
            }

            CameraIsp_WorkQueueFlush(pChData, (nPreChDataOpenedCounter == 1) ? 0 : 0xFF, 1);
        }
    }
    else
    {
        u32 nChMap;

        if (CameraIsp_WorkQueueInit(pChData, nPreChDataOpenedCounter))
        {
            ISPMID_ERR("%s, line:%d CameraIsp_WorkQueueInit error!\n", __FUNCTION__, 12194);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (pOpenAttr->ptMemAlloc)
        {
            g_tIspMidHandler.tMemAlloc = *pOpenAttr->ptMemAlloc;
        }

        nChMap = DrvIsp_GetDebugFenceID(hIsp, 7) | (1 << pOpenAttr->nSerialCh);
        DrvIsp_SetDebugFenceID(hIsp, 7, nChMap);

        pChData->nOpenSeq = ++g_nIspOpenSeq;
    }

    CameraIsp_EnableIspRegShadow(pOpenAttr->eMode, 0, 0);

    if (IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
    {
        pOpenAttr->n3DNRLevel = 0;

        CameraIsp_InitChannelFmt(pOpenAttr, pChData);
        CameraIsp_InitIspAttribute(pOpenAttr, pChData, &tIspAttr);

        if (!CameraIsp_VifCh2IspPipe(nVifCh, pChData))
        {
            DrvIsp_SetDebugFenceID(hIsp, 6, IspMid_IsFrameMode(pOpenAttr->eMode));
            CameraIsp_RegisterCallbackAPI(pChData);
        }

        if (nPreChDataOpenedCounter == 0)
        {
            DrvIsp_PowerOn(hIsp, IspMid_IsFrameMode(pChData->eRunningMode));
        }

        if (!IspMid_IsFrameMode(pChData->eRunningMode) || (g_nIspSkipFuncFlag & 0x80))
        {
            DrvIsp_ApplyIspBypassMode(hIsp);

            Camera3DNR_Enable(pChData->n3DnrLevel);

            DrvIsp_InOutModeConfig(hIsp, &pChData->tIspAttr);

            CameraIsp_HdrPipeInit(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pOpenAttr, pChData, &pChData->tIspAttr);
        }

        ISPMID_INFO("nFlagCus3A = 0x%x\n", g_tIspMidHandler.nFlagCus3A[pOpenAttr->nSerialCh]);
        pChData->nFlagCus3A = 0;

        if (!(pChData->nCtrlFlag & 0xA))
        {
            g_tIspMidHandler.nCurSerialCh = pOpenAttr->nSerialCh;
            pChData->bChEnabled = 1;

            ISPMID_DBG("[%s] ISP bypass mode\n", __FUNCTION__);
            goto MhalCameraOpen_Exit;
        }
    }
    else
    {
        DrvIsp_SetDebugFenceID(hIsp, 6, IspMid_IsFrameMode(pOpenAttr->eMode));
    }

    if (pChData->bChEnabled)
    {
        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            Camera3DNR_DeInit(pChData);
        }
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

        if (IspMid_IsSensorBindExist(pChData->nSensorID))
            CameraIspAlgo_DoHdrLinearAeConversion(nVifCh, pOpenAttr->eMode, pChData, &tSnrShutterInfo, u32SnrGainMinInfo, u32SnrGainMaxInfo);

        if (pChData->nCtrlFlag & 0x70)
            CameraIsp_ReopenEvent(nVifCh);

        AeInitParamConversion(pChData->tAe.hAe, &pChData->tAe.tAeInitParam);

        DrvAlgo_IF_IQ_ForceTrigIQ(pChData->tIq[pChData->ntIq_active_index].hIq, IQ_PA_ALL, 0);
    }

    if (!IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
    {
        CameraIsp_InitChannelFmt(pOpenAttr, pChData);
        CameraIsp_InitIspAttribute(pOpenAttr, pChData, &tIspAttr);
    }

    CameraIsp_EnableChannel3A(pOpenAttr->nSerialCh, g_tIspMidHandler.nFlagCus3A[pOpenAttr->nSerialCh]);
    ISPMID_INFO("ShutDelay= %d, GainDelay= %d\n", pChData->tSrInfo.nAEShutterDelay, pChData->tSrInfo.nAEGainDelay);
    ISPMID_INFO("nFlagCus3A = 0x%x\n", pChData->nFlagCus3A);
    ISPMID_INFO("nCtrlFlag = 0x%x\n", pChData->nCtrlFlag);

    if (!pChData->bChEnabled)
    {
        u32 nIqfileIndex;

        CameraIsp_Sync3AInit(pOpenAttr->nSerialCh, pOpenAttr, pChData);

        if ((pChData->nCtrlFlag & 0x71) && CameraIsp_StatisticsAllocateBuffer(pOpenAttr, pChData))
        {
            ISPMID_DBG("%s, line:%d CameraIsp_StatisticsAllocateBuffer error!\n", __FUNCTION__, 12359);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (CameraMload_Init(pOpenAttr, pChData))
        {
            ISPMID_DBG("%s, line:%d CameraMload_Init error!\n", __FUNCTION__, 12368);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        nIqfileIndex = IspMid_IsSensorBindExist(pChData->nSensorID) ? pChData->nSensorID : 0;

        if (CameraIspAlgo_LoadIQFile(nIqfileIndex, &pChData->sIspCfgDbgHnd))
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
            pChData->tAe.tAeOutput.IRGain = 1024;

            pChData->tAwb.tAwbOutput.tGain.nRgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nGrgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nGbgain = 1024;
            pChData->tAwb.tAwbOutput.tGain.nBgain = 1024;

            ISPMID_ERR("\nCameraIspAlgo_LoadIQFile FAIL !!!!!! Line: %d", 12407);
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

            CameraIspAlgo_3A_IQ_Init(pChData, pOpenAttr->nSerialCh, &tSnrShutterInfo, u32SnrGainMinInfo, u32SnrGainMaxInfo, u32IspGainMax, tIspAttr.u16IQWidth, tIspAttr.u16IQHeight, u16AwbRGain, u16AwbGGain, u16AwbBGain);

            if (pChData->nCtrlFlag & 0x10)
                CameraIsp_TriggerAlgoEvent(pOpenAttr->nSerialCh, E_ALGO_TYPE_AE, 1);
            if (pChData->nCtrlFlag & 0x20)
                CameraIsp_TriggerAlgoEvent(pOpenAttr->nSerialCh, E_ALGO_TYPE_AWB, 1);
            if (pChData->nCtrlFlag & 0x40)
                CameraIsp_TriggerAlgoEvent(pOpenAttr->nSerialCh, E_ALGO_TYPE_AF, 1);
        }
    }

    if (!IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL))
    {
        if (!IspMid_IsFrameMode(pChData->eRunningMode) || ((IspMid_IsFrameMode(pChData->eRunningMode) == 1) && !pChData->bChEnabled))
        {
            nRet = CameraIspAlgo_WDR_AllocateBuffer(pOpenAttr, pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);
            if (nRet)
            {
                ISPMID_DBG("%s, line:%d CameraIspAlgo_WDR_AllocateBuffer error!\n", __FUNCTION__, 12496);
                goto MhalCameraOpen_Exit;
            }
        }

        if (!IspMid_IsFrameMode(pChData->eRunningMode) || (nPreChDataOpenedCounter == 0))
        {
            CameraIspAlgo_WDR_Init(pChData, pChData->tIspAttr.u16IQWidth, pChData->tIspAttr.u16IQHeight);
        }

        nRet = Camera3DNR_AllocateBuffer(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pOpenAttr->ptMemAlloc, pChData->n3DnrLevel);
        if (nRet)
        {
            ISPMID_ERR("[%s] line: %d Camera3DNR_AllocateBuffer Error!!!!!\n", __FUNCTION__, 12512);
            nRet = -1;
            goto MhalCameraOpen_Exit;
        }

        if (!IspMid_IsFrameMode(pChData->eRunningMode) || (g_nIspSkipFuncFlag & 0x80))
        {
            CameraIspAlgo_3A_ConfigCheck(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            CameraIspAlgo_3A_IQ_Config(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);
            CameraIspAlgo_3A_ConfigRestore(pOpenAttr->nSerialCh, pChData, &pChData->tIspAttr);

            DrvIsp_InOutModeConfig(hIsp, &pChData->tIspAttr);

            if (CameraIsp_HdrPipeAllocateBuffer(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pOpenAttr, pChData, &pChData->tIspAttr))
            {
                ISPMID_ERR("[%s] line: %d CameraIsp_HdrPipeAllocateBuffer Error!!!!!\n", __FUNCTION__, 12538);
                nRet = -1;
                goto MhalCameraOpen_Exit;
            }
            CameraIsp_HdrPipeInit(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pOpenAttr, pChData, &pChData->tIspAttr);
        }
        else if (g_nIspSkipFuncFlag & 0x400)
        {
            CameraIsp_HdrPipeAllocateBuffer(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pOpenAttr, pChData, &pChData->tIspAttr);
        }

        CameraIsp_RegisterCallbackAPI(pChData);

        if (!IspMid_IsFrameMode(pChData->eRunningMode) || (nPreChDataOpenedCounter == 0))
        {
            DrvIsp_PowerOn(hIsp, IspMid_IsFrameMode(pChData->eRunningMode));
        }
    }

    g_tIspMidHandler.nCurSerialCh = pOpenAttr->nSerialCh;
    pChData->bChEnabled = 1;

    {
        int nDstIqIdx;

        CameraIspAlgo_DoIq(pChData, NULL);
        CameraISP_UpdateIqShdPerFrame(pChData);
        CameraIspAlgo_RefreshIqGainData(pChData);

        for (nDstIqIdx = (pChData->ntIq_active_index + 1) % 3; nDstIqIdx != pChData->ntIq_active_index; nDstIqIdx = (nDstIqIdx + 1) % 3)
        {
            memcpy(&pChData->tIq[nDstIqIdx], &pChData->tIq[pChData->ntIq_active_index], sizeof(IqInfo_t));
        }
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode) || (g_nIspSkipFuncFlag & 0x80))
    {
        _CameraIsp_ApplyIQ(&g_tIspMidHandler, pOpenAttr->nSerialCh, eCameraIqGroup0_FS, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
        _CameraIsp_ApplyIQ(&g_tIspMidHandler, pOpenAttr->nSerialCh, eCameraIqGroup0_FE, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);

        DrvIsp_ClrCmdqIrq(hIsp, E_ISP_CMDQ_IRQ_MLOAD_DONE);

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

    if (!IspMid_IsYUV(pOpenAttr->ePixelFmt, NULL) && ((nPreChDataOpenedCounter == 0) || !IspMid_IsFrameMode(pChData->eRunningMode)))
    {
        Camera3DNR_Enable(0);
        Camera3DNR_SoftwareResetFor1stFrame(0);
        Camera3DNR_Init(pChData, &pChData->stDnrAttr, &pChData->tIspAttr, pChData->n3DnrLevel);
        Camera3DNR_SoftwareResetFor1stFrame(pChData->n3DnrLevel);
        Camera3DNR_Enable(pChData->n3DnrLevel);
        pChData->bMotionOff = (pChData->n3DnrLevel != 0);
    }

MhalCameraOpen_Exit:
    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        CameraIsp_EnableIspRegShadow(pOpenAttr->eMode, 0, 1);
    }

    if (!IspMid_IsFrameMode(pChData->eRunningMode) || (g_nIspSkipFuncFlag & 0x80))
    {
        CameraIsp_MaskIspInput(pChData->eRunningMode, CameraIsp_VifCh2IspPipe(nVifCh, pChData), 0);
    }

    if (nRet == -1)
    {
        CameraIsp_Sync3ADeinit(pOpenAttr->nSerialCh, pChData);
        CameraIsp_HdrPipeReleaseBuffer(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);
        Camera3DNR_ReleaseBuffer(pChData);
        CameraIspAlgo_WDR_ReleaseBuffer(pChData);

        CameraMload_DeInit(pChData);

        CameraIsp_StatisticsReleaseBuffer(pChData);
        CameraIsp_WorkQueueDeInit(pChData, nPreChDataOpenedCounter);

        g_tIspMidHandler.pChData[pOpenAttr->nSerialCh] = NULL;
        CamOsMemRelease(pChData);
    }
    else
    {
        if (!CameraIsp_VifCh2IspPipe(nVifCh, pChData))
        {
            CameraIspCmdqBuffer_Init(pOpenAttr, pChData);
        }
    }

MhalCameraOpen_Unlock:
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    return nRet;
}

void MhalCameraClose(u32 nSerialCh)
{
    IspMidChData_t *pChData;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    unsigned int nCurChDataOpenedCounter;

    ISPMID_DBG("\n===== %s begin, ch = %d, VifMask: 0x%x ===== \n", __FUNCTION__, nSerialCh, DrvIsp_Vif_GetInputMask(hIsp));

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    pChData = g_tIspMidHandler.pChData[nSerialCh];

    if (!pChData)
    {
        ISPMID_ERR("%s channel %u already closed\n", __FUNCTION__, nSerialCh);
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return;
    }

    if (pChData->bChEnabled)
    {
        u32 nChMap;
        unsigned int nVifCh;

        if (!IspMid_IsFrameMode(pChData->eRunningMode))
        {
            if (!(DrvIsp_Vif_GetInputMask(hIsp) & 0x1) || (!(DrvIsp_Vif_GetInputMask(hIsp) & 0x2) && IspMid_IsHdrType((CameraHDRType_e)pChData->tIspAttr.eHdrType)))
            {
                ISPMID_DBG("\n ------[%s] Warning : VifMask config may NOT correct !!!!!! ------\n", __FUNCTION__);
            }
        }

        if (pChData->nCtrlFlag & 0x10)
            CameraIsp_TriggerAlgoEvent(nSerialCh, E_ALGO_TYPE_AE, 0);
        if (pChData->nCtrlFlag & 0x20)
            CameraIsp_TriggerAlgoEvent(nSerialCh, E_ALGO_TYPE_AWB, 0);
        if (pChData->nCtrlFlag & 0x40)
            CameraIsp_TriggerAlgoEvent(nSerialCh, E_ALGO_TYPE_AF, 0);

        CameraIsp_EnableChannel3A(nSerialCh, 0);

        pChData->bChEnabled = 0;
        CameraIsp_Sync3ADeinit(nSerialCh, pChData);
        nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter();

        if (!IspMid_IsFrameMode(pChData->eRunningMode) || (nCurChDataOpenedCounter == 0))
        {
            CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
            CameraChangeMhalCmdqIF(NULL, 0);
            CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
        }

        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

        nChMap = DrvIsp_GetDebugFenceID(hIsp, 7) & ~(1 << nSerialCh);
        DrvIsp_SetDebugFenceID(hIsp, 7, nChMap);

        if (nCurChDataOpenedCounter == 0)
            CameraIsp_UnRegisterCallbackAPI(pChData);

        if (!IspMid_IsFrameMode(pChData->eRunningMode) && !CameraIsp_VifCh2IspPipe(nVifCh, pChData))
        {
            DrvIsp_SetIspInputMask(hIsp, 0, 1, 0);
            DrvIsp_SetIspInputMask(hIsp, 1, 1, 0);
        }

        if (nCurChDataOpenedCounter == 0)
        {
            CameraIspCmdqBuffer_IndexMode_ReleaseService();

            if (!IspMid_IsFrameMode(pChData->eRunningMode))
            {
                CameraIspCmdqBuffer_CleanCmdq();
            }
            CameraIspCmdqBuffer_DeInit(pChData);
        }
        else
        {
            CameraIspCmdqBuffer_IndexMode_DeInit(pChData);
        }

        if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && !(pChData->nCtrlFlag & 0xA))
        {
            if (nCurChDataOpenedCounter == 0)
            {
                DrvIsp_PowerOff(hIsp, IspMid_IsFrameMode(pChData->eRunningMode));
            }
            else if (CameraIsp_VifCh2IspPipe(nVifCh, pChData) == 2)
            {
                DrvIsp_PowerOffYuvPipe(hIsp);
            }
        }
        else
        {
            if (IspMid_IsYUV(eCameraPixelFormat_Invalid, pChData) && nCurChDataOpenedCounter && (CameraIsp_VifCh2IspPipe(nVifCh, pChData) == 2))
                DrvIsp_PowerOffYuvPipe(hIsp);

            CameraIsp_WorkQueueFlush(pChData, nCurChDataOpenedCounter, 0);
            CameraIsp_WorkQueueDeInit(pChData, nCurChDataOpenedCounter);

            if (nCurChDataOpenedCounter == 0)
                CameraIsp_HdrPipeDeInit(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);

            CameraIsp_EnableIspRegShadow(pChData->eRunningMode, 0, 0);

            if (nCurChDataOpenedCounter == 0)
            {
                Camera3DNR_DeInit(pChData);

                CameraIspAlgo_3A_StatisticDeInit();
                CameraIspAlgo_WDR_DeInit(pChData);

                DrvIsp_ExtWdmaActDisable(hIsp, ISP_WDMA_ISP_OUT, 1);

                DrvIsp_PowerOff(hIsp, IspMid_IsFrameMode(pChData->eRunningMode));
            }

            CameraIspAlgo_WDR_ReleaseBuffer(pChData);
            CameraIsp_HdrPipeReleaseBuffer(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);
            Camera3DNR_ReleaseBuffer(pChData);

            CameraIspAlgo_3A_IQ_DeInit(pChData);

            {
                u32 nIqfileIndex = IspMid_IsSensorBindExist(pChData->nSensorID) ? pChData->nSensorID : 0;

                if (pChData->sIspCfgDbgHnd)
                    CameraIspAlgo_UnloadIQFile(nIqfileIndex, &pChData->sIspCfgDbgHnd);

                pChData->sIspCfgDbgHnd = NULL;
            }

            CameraMload_DeInit(pChData);

            CameraIsp_StatisticsReleaseBuffer(pChData);
        }
    }

    g_au8AeSource[nSerialCh] = 0;
    memset(pChData, 0, sizeof(IspMidChData_t));

    g_tIspMidHandler.pChData[nSerialCh] = NULL;
    CamOsMemRelease(pChData);

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);

    ISPMID_DBG("===== %s, %d end. ===== \n", __FUNCTION__, 12878);
}

void _MhalCameraInsideClose(u32 nSerialCh)
{
    IspMidChData_t *pChData;
    unsigned int nCurChDataOpenedCounter;

    ISPMID_DBG("\n===== %s begin, ch = %d, VifMask: 0x%x ===== \n", __FUNCTION__, nSerialCh, DrvIsp_Vif_GetInputMask(DrvIsp_GetHandle()));

    pChData = g_tIspMidHandler.pChData[nSerialCh];

    if (!pChData)
    {
        ISPMID_ERR("%s channel %u already closed\n", __FUNCTION__, nSerialCh);
        return;
    }

    if (pChData->bChEnabled)
    {
        unsigned int nVifCh;

        if (pChData->nCtrlFlag & 0x10)
            CameraIsp_TriggerAlgoEvent(nSerialCh, E_ALGO_TYPE_AE, 0);
        if (pChData->nCtrlFlag & 0x20)
            CameraIsp_TriggerAlgoEvent(nSerialCh, E_ALGO_TYPE_AWB, 0);
        if (pChData->nCtrlFlag & 0x40)
            CameraIsp_TriggerAlgoEvent(nSerialCh, E_ALGO_TYPE_AF, 0);

        CameraIsp_EnableChannel3A(nSerialCh, 0);

        pChData->bChEnabled = 0;
        CameraIsp_Sync3ADeinit(nSerialCh, pChData);
        nCurChDataOpenedCounter = CameraIsp_ChDataOpenedCounter();
        ISPMID_DBG("===== OpenedCounter=%d ===== \n", nCurChDataOpenedCounter);

        nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

        CameraIspCmdqBuffer_IndexMode_DeInit(pChData);

        CameraIsp_WorkQueueFlush(pChData, nCurChDataOpenedCounter, 0);
        CameraIsp_WorkQueueDeInit(pChData, nCurChDataOpenedCounter);

        if (nCurChDataOpenedCounter == 0)
        {
            CameraIsp_HdrPipeDeInit(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);

            Camera3DNR_DeInit(pChData);

            CameraIspAlgo_3A_StatisticDeInit();
            CameraIspAlgo_WDR_DeInit(pChData);
        }

        CameraIspAlgo_WDR_ReleaseBuffer(pChData);
        CameraIsp_HdrPipeReleaseBuffer(CameraIsp_VifCh2IspPipe(nVifCh, pChData), pChData);
        Camera3DNR_ReleaseBuffer(pChData);

        CameraIspAlgo_3A_IQ_DeInit(pChData);

        {
            u32 nIqfileIndex = IspMid_IsSensorBindExist(pChData->nSensorID) ? pChData->nSensorID : 0;

            if (pChData->sIspCfgDbgHnd)
                CameraIspAlgo_UnloadIQFile(nIqfileIndex, &pChData->sIspCfgDbgHnd);

            pChData->sIspCfgDbgHnd = NULL;
        }

        CameraMload_DeInit(pChData);

        CameraIsp_StatisticsReleaseBuffer(pChData);
    }

    memset(pChData, 0, sizeof(IspMidChData_t));

    ISPMID_DBG("===== %s, %d end. ===== \n", __FUNCTION__, 13065);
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
