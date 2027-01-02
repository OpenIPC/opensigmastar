#include "../../../common/mhal_common.h"
#include "../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/mhal_earlyinit_para.h"
#include "../../../common/hal_isp_cmdq_if.h"
#include "cam_os_wrapper.h"
#include "../../inc/isplog.h"
#include "../../pub/libcamera.h"
#include "../../pub/libcamera_cus3a.h"
#include "../../../ispalgo/hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../pub/libcamera_iq_struct.h"
#include "../../../cus3a/drv/pub/cus3a_common.h"
#include "../../../mload/drv/inc/mload_common.h"
#include "../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../../mload/drv/pub/mdrv_mload.h"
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
#include "../../../isp/drv/pub/drv_isp_shadow.h"
#include "../../../ispalgo/drv/pub/drv_ms_rwcfg.h"
#include "../../../ispalgo/drv/pub/isp_3a_if.h"
#include "../../../sensorif/drv/pub/drv_sensor_if.h"
#include "../../../isp/drv/pub/drv_isp.h"
#include "../../inc/isp_utility.h"
#include "../../inc/libcamera_private.h"
#include "../../inc/isp_cus3a_sync.h"
#include "../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../../ispalgo/hal/infinity6b0/pub/mi_isp_iq_datatype.h"
#include "../../../vif/hal/infinity6b0/pub/vif_datatype.h"
#include "../../../ispalgo/hal/infinity6b0/inc/camalgo/iq_regset.h"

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
    long long unsigned int u64FramePTS;
    unsigned int u32FenceID;
} IspFramePtsData_t;

void CameraIspSetCus3ABypass(int mode, int bypass);
inline unsigned int CameraIspGetCus3ABypass(void);
long long unsigned int CameraGetCurTime(CamOsTimeDiffUnit_e eUnit);
unsigned char CameraIsp_MaskVifInput(CameraMode_e eRunningMode, unsigned int nPipe, unsigned char u8MaskEn);
unsigned char CameraIsp_MaskIspInput(CameraMode_e eRunningMode, unsigned int nPipe, unsigned char u8MaskEn);
unsigned int CameraIsp_EnableIspRegShadow(CameraMode_e eRunningMode, unsigned int nPipe, unsigned char u8En);
void IspMidRegWM(MHAL_CMDQ_CmdqInterface_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int uVal, short unsigned int Mask);
short unsigned int IspReadRegWithBankAddr(unsigned int u32BankAddr);
int CameraIsp_RegisterCallbackAPI(IspMidChData_t *pChData);
int CameraIsp_UnRegisterCallbackAPI(IspMidChData_t *pChData);
unsigned char IspMid_IsFrameMode(CameraMode_e eMode);
unsigned char IspMid_IsEnableHdrPipe(CameraMode_e eMode);
inline unsigned char IspMid_IsHdrType(CameraHDRType_e eHdrType);
unsigned char IspMid_IsRGBIRType(SEN_RGBIR eRGBIRID);
unsigned char IspMid_IsPost3DNR(CameraMode_e eMode, CameraHDRType_e eHdrType);
unsigned char IspMid_IsYUV(CameraPixelFormat_e ePixelFmt, IspMidChData_t *pChData);
unsigned char IspMid_IsGamma16to12Enable(CameraMode_e eMode, CameraHDRType_e eHdrType, CameraPixelFormat_e ePixelFmt);
inline unsigned char IspMid_IsSensorBindExist(unsigned int nSensorID);
static inline void _IspIqApplyShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char bLoadAll, HalIspRegShadowPerFrame_t *pShdPerFrame);
static void _CameraIsp_ApplyIQ(IspMidHandle_t *pIspMidHandler, unsigned int nChIndex, CameraIqGroup_e eIqGroup, unsigned int utIq_index, unsigned int utIqPerFrame_index);
void Camera3DNR_GetConfigByLevel(unsigned int n3DnrLevel, unsigned int *pnDnrEngineToEnableNum, Isp3DNRCompressLevel_e *ptDnrEngineBitDepth);
static void Camera3DNR_SoftwareResetFor1stFrame(unsigned int u323dnr_level);
void Camera3DNR_Enable(unsigned int n3DnrLevel);
unsigned char Camera3DNR_BlockWidth(unsigned char u8DramID, IspDNRDramRowMode_e RowMode, Isp3DNRCompressLevel_e BitDepth, unsigned int width);
int Camera3DNR_AllocateBuffer(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, CameraMemAlloctor_t *ptMemAlloc, unsigned int n3DnrLevel);
int Camera3DNR_ReleaseBuffer(IspMidChData_t *pChData);
void Camera3DNR_Init(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, unsigned int n3DnrLevel);
void Camera3DNR_DeInit(IspMidChData_t *pChData);
int CameraIsp_StatisticsAllocateBuffer(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_StatisticsReleaseBuffer(IspMidChData_t *pChData);
int CameraMload_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraMload_DeInit(IspMidChData_t *pChData);
void CameraIsp_3A_FrameCntInit(IspMidChData_t *pChData, unsigned int nSerialCh);
int CameraIspAlgo_GetAeHdrModeBySensorGainShutter(unsigned int u32ae_gain_ctl_num, unsigned int u32ae_shutter_ctl_num, unsigned char eRunningMode, unsigned char *pu8hdr_mode);
int CameraIspAlgo_DoHdrLinearAeConversionParam(ISP_AE_HDR_Linear_Conversion_Input_t *input_param, ISP_AE_HDR_Linear_Conversion_Output_t *output_param);
int CameraIspAlgo_DoHdrLinearAeConversion(unsigned int nVifCh, CameraMode_e eMode, IspMidChData_t *pChData, SensorShutterInfo_t *ptSensorShutterInfo, unsigned int nSnrGainMin, unsigned int nSnrGainMax);
void CameraIspAlgo_3A_IQ_Init(IspMidChData_t *pChData, unsigned int nSerialCh, SensorShutterInfo_t *pShutterInfo, unsigned int GainMinInfo, unsigned int GainMaxInfo, unsigned int IspGainMax, short unsigned int IQWidth, short unsigned int IQHeight, short unsigned int Rgain, short unsigned int Ggain, short unsigned int Bgain);
void CameraIspAlgo_3A_IQ_DeInit(IspMidChData_t *pChData);
inline void CameraIspAlgo_SnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
inline void CameraIspAlgo_RoseSnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
void CameraIspAlgo_IQ_SizeConfig(unsigned int nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_StatisticInit(IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
void CameraIspAlgo_3A_StatisticDeInit(void);
static int CameraIspAlgo_WDR_ReleaseBuffer(IspMidChData_t *pChData);
void CameraIspAlgo_WDR_DeInit(IspMidChData_t *pChData);
void CameraIspAlgo_3A_IQ_Config(unsigned int nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
inline void CameraIspAlgo_3A_IQ_LoadApiBin(unsigned int nSerialCh);
void CameraIspAlgo_DoAe(ISP_DRV_HANDLE isp_drv_handle, IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_DoAwb(IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_DoIq(IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_DoIqPerFrame(IspMidChData_t *pChData, IspAllStats_t *ptStats);
void CameraIspAlgo_RefreshIqGainData(IspMidChData_t *pChData);
int CameraTimeDiff(CameraTimeInfo_t *ptStart, CameraTimeInfo_t *ptEnd, CamOsTimeDiffUnit_e eUnit);
void CameraIspAlgo_UpdateIQ(IspMidChData_t *pChData, IspAllStats_t *ptStats, unsigned int u32FrameNum);
void CameraIsp_SensorShutterGainCompensation(unsigned int nVifCh, IspMidChData_t *pChData);
void IspMidWqApplyIqShadow(void *pParam);
void CameraIsp_AddIqShadowWorkQueue(unsigned int nSerialCh, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32IspShadowFrmCntDiff, CameraIqGroup_e eCameraShadowGroup);
void IspMidWqApplyDGain(void *pParam);
static inline void IspMidWqApplyDGainBypassMode(void *pParam);
void IspWqIspApplyAeOutputParam(void *pParam);
void CameraIsp_AddDGainWorkQueue(unsigned int nSerialCh, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32Dgain_Frm_Cnt_Diff);
void CameraISP_AddDGainBypassModeWorkQueue(unsigned int nSerialCh, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32Dgain_Frm_Cnt_Diff);
inline void IspMidWqSetSensorShutter(void *pParam);
inline void IspMidWqSetSensorGain(void *pParam);
void CameraIsp_AddSensorShutterGainWorkQueue(unsigned int nVifCh, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32Shutter_Frm_Cnt_Diff, unsigned int u32Gain_Frm_Cnt_Diff);
void CameraISP_AddAeOutputParamWorkQueue(unsigned int nChSerialNum, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32IspAeOutputParamFrameDiff);
void CameraIsp_SensorAeNotify(unsigned int nVifCh, IspMidChData_t *pChData, SensorNotifyType_e eNofityFrameType);
void CameraIspAlgo_AWB_SwitchSourceHdrPipe(unsigned int nSerialCh, IspMidChData_t *pChData);
void FrameDoneProc(void *pData, void *pParam);
void FrameStartProc(void *pData, void *pParam);
void EarlyAeDoneProc(void *pData, void *pParam);
int CameraContextSwitch(unsigned int nSerialCh, long long unsigned int nMetaInfo);
static int CameraMemAlloc(unsigned char *pu8Name, unsigned int nSize, long long unsigned int *pPtr);
static int CameraMemFree(long long unsigned int u64MiuAddr);
static void *CameraMemMap(long long unsigned int u64MiuAddr, unsigned int u32Size, unsigned char bCache);
static void CameraMemUnmap(void *pVirtAddr);
static int CameraFlushCache(void *pVirtAddr, unsigned int u32Size);
int CameraAllocDmaBuffer(void *ptMemAlloc, char *pName, unsigned int nReqSize, unsigned int *pPhysAddr, unsigned int *pVirtAddr, unsigned int *pMiuAddr, unsigned char bCache);
int CameraFreeDmaBuffer(unsigned int nMiuAddr, unsigned int nVirt, unsigned int nBufSize);
int CameraIsp_WorkQueueInit(IspMidChData_t *pChData, unsigned int u32OpenCnt);
int CameraIsp_WorkQueueFlush(IspMidChData_t *pChData, unsigned int u32OpenCnt);
int CameraIsp_WorkQueueDeInit(IspMidChData_t *pChData, unsigned int u32OpenCnt);
int CameraIsp_InitChannelFmt(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIsp_InitIspAttribute(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeAllocateBuffer(unsigned int nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeReleaseBuffer(unsigned int nPipe, IspMidChData_t *pChData);
int CameraIsp_HdrPipeInit(unsigned int nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr);
int CameraIsp_HdrPipeDeInit(unsigned int nPipe, IspMidChData_t *pChData);
static int CameraIsp_RawFetchConfig(CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int CameraRawFetch(unsigned int nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);
int CameraRawFetchTrigger(unsigned int nSerialCh, CameraRawFetchNode_e eNode);
static int CameraIsp_RawStoreConfig(CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg);
inline void CameraISP_ImageStoreLineCntHitProc(void *pData, void *pParam);
int CameraRawStore(unsigned int nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);
int CameraIspAlgo_LoadIQFile(unsigned int nCh, void **hnd);
void CameraIspAlgo_UnloadIQFile(unsigned int nSensorId, void **hnd);
int CameraCapture3AStatistic(unsigned int u32BufType, unsigned int u32VirAddr);
int CameraGetAeStats(int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, unsigned int *pBlkX, unsigned int *pBlkY);
int CameraGetAwbStats(int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, unsigned int *pBlkX, unsigned int *pBlkY);
int CameraGetHistoStats(int nCh, int nHistoSel, unsigned int nBufSize, short unsigned int *pHisto);
int CameraGetAfStats(int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, unsigned int row_num);
int CameraGetRgbIrHistoStats(int nCh, unsigned int nBufSize, short unsigned int *pHisto);
int CameraSetAF_ROI_Mode(int nCh, MS_CAM_AF_ROI_MODE *pROI_data);
int CameraGetAF_ROI_Mode(int nCh, MS_CAM_AF_ROI_MODE *pROI_data);
int CameraSetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, unsigned char Win_id);
int CameraGetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, unsigned char Win_id);
int CameraSetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int CameraGetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr);
int CameraSetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq);
int CameraGetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq);
int CameraGetAeInitStatus(int nCh, CusAeInitParam_t *pStatus);
int CameraGetAeCurStatus(int nCh, CusAEInfo_t *pStatus);
int CameraSetAeParam(int nCh, CusAEResult_t *pInput);
int CameraGetAwbCurStatus(int nCh, CusAWBInfo_t *pStatus);
int CameraSetAwbParam(int nCh, CusAwbOutput_t *pParam);
int CameraSetAeWinBlock(int nCh, unsigned int nBlkNumX, unsigned int nBlkNumY);
int CameraSetAeWinBlockRange(int nCh, RECT_t *pstRect);
int CameraSetAwbWinBlock(int nCh, unsigned int nBlkNumX, unsigned int nBlkNumY, unsigned char acc_enh_ratio);
int CameraSetAwbWinBlockRange(int nCh, RECT_t *pstRect);
int CameraGetAwbWinBlock(int nCh, unsigned int *pnBlkNumX, unsigned int *pnBlkNumY, unsigned char *pacc_enh_ratio);
int CameraSetHistoWins(int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraGetHistoWins(int nCh, MS_CAM_AE_HIST_WIN *pHistoWin);
int CameraSetEarlyAeDone(int nCh, MS_CAM_EARLY_AE_DONE_T *ptIspEarlyAeDone);
int CameraIsp_EnableChannel3A(unsigned int nSerialCh, Cus3AEnable_t *pEn);
int CameraIsp_EnableCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn);
int CameraIsp_GetStatusCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn);
int CameraIsp_SensorI2cRead(unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_SensorI2cWrite(unsigned int nCh, CusSensorI2cParam *ptI2cParam);
int CameraIsp_GetFrameMetaDataInfo(unsigned int nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo);
int CameraIsp_SaveFrameMetaDataInfoToPool(IspMidChData_t *pChData);
int CameraIsp_SetNextFramePTS(CameraSetFramePts_t *ptSetFramePts);
int CameraIspEnableIrq(CameraIrqMode_e eMode, unsigned int u32Enable);
int CameraIspCheckIrq(CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus);
int CameraIsp_GetIrqNum(unsigned int *pIrqNum);
int CameraIsp_Suspend(void);
inline int CameraIsp_Resume(void);
int CameraCheckExtWdma420(void);
int CameraIspAssignMetadataBuffer(unsigned int nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer);
inline void CameraIsp_TriggerFrameEvent(unsigned int nSerialCh, unsigned int nType);
inline void CameraIsp_TriggerAlgoEvent(unsigned int nSerialCh, CUS3A_ALGO_TYPE_e eType, unsigned char bEn);
int CameraISP_ImageGetResolution(unsigned int u32channel, unsigned int u32Node, unsigned int *pu32width, unsigned int *pu32height, unsigned int *pu32PixelDepth);
int CameraISP_ImageStoreGetCounter(unsigned int u32Channel, unsigned int *pu32IspImageStoreCounter);
inline void CameraISP_ImageStoreDoneProc(void *pData, void *pParam);
unsigned char CameraIspCheckExtDmaRequestFromTool(unsigned int nCh, unsigned int *pAddr);
int CameraISP_ImageStoreEnable(unsigned int u32Channel, unsigned int u32Enable, unsigned int u32PhysicalAddr, unsigned int u32Width, unsigned int u32Height, unsigned int u32Node);
void CameraIsp_HdrPipeRdmaDoneProc(void *pData, void *pParam);
void CameraIsp_CaptureHdrRawRdmaDoneProc(void *pData, void *pParam);
void CameraIsp_CaptureHdrRawWdmaDoneProc(void *pData, void *pParam);
int CameraIsp_CaptureHdrPipeRawImage(unsigned int u32nChannel, unsigned int u32Enable, unsigned int u32PhysicalAddress, unsigned int u32Width, unsigned int u32Height, unsigned int u32PixelDepth);
void CameraIsp_CaptureRawDmaDoneProc(void *pData, void *pParam);
int CameraIsp_CaptureRawImage(unsigned int u32nChannel, unsigned int u32Pipe, unsigned int u32PhysicalAddress);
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
IspCmdqIf_t *CameraChangeIspRegCmdqIF(IspCmdqIf_t *pNew);
MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(MHAL_CMDQ_CmdqInterface_t *pNew, unsigned char bCmdQBufEn);
int CameraCmdqGetCmdqService(void);
void CameraCmdqReleaseCmdqService(void);
int CameraIspCmdqBuffer_Init(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData);
int CameraIspCmdqBuffer_DeInit(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_GetNextWrBufPtr(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_FinishBufferWrite(IspMidChData_t *pChData);
inline int CameraIspCmdqBuffer_Process(IspMidChData_t *pChData);
int CameraIspCmdqBuffer_CleanCmdq(void);
void CameraOS_MutexLock(void);
void CameraOS_MutexUnlock(void);
void IspMidEarlyInit(void);
void CameraFinalRelease(void);
int CameraDebugShowInfo(unsigned int nCh, char *sBuf, unsigned int nMaxLen);
void CameraDebugSetSensorFPS(int nCh, unsigned int nFps);
MLOAD_HANDLE CameraDebugGetMloadHandle(void);
void CameraDebugSetControlFlag(int nCh, unsigned int nItem, unsigned char bEn);
void CameraDebugAE(int nCh, int cmd, int val);
void CameraDebugAWB(int nCh, int cmd, int val);
void CameraDebugAF(int nCh, int cmd, int val);
void CameraDebugIQ(int nCh, int cmd, int val);
unsigned int CameraIsp_ChDataOpenedCounter(void);
unsigned int CameraIsp_GetVifChBySensorId(unsigned int nSensorId);
inline unsigned int CameraIsp_GetVifHdrChOffset(void);
unsigned int CameraIsp_VifCh2IspPipe(unsigned int nVifCh, IspMidChData_t *pChData);
int CameraIsp_CheckOpenAttrParamValid(CameraOpenAttr_t *pOpenAttr);
inline void CameraIspFPGA_LoadRegister(CameraOpenAttr_t *pOpenAttr);
int MhalCameraOpen(CameraOpenAttr_t *pOpenAttr);
void MhalCameraClose(unsigned int nSerialCh);
int CameraOpen(CameraMode_e eMode);
void CameraClose(void);
int CameraInit(void);
void CameraDeInit(void);

void ISP_RegWM(void *pVirtBase, short unsigned int nOffset, short unsigned int nVal, short unsigned int nMask);
int ms_get_temp(void);
int IQ_Debug_Check(iq_handle_t *handle, MS_U8 *ip_ind);
int IQ_Trigger_Froce(iq_handle_t *handle);
MS_S32 IQ_API20_Trigger_CHK(iq_handle_t *handle);
int IQ_Trigger_API(iq_handle_t *handle);
MS_S32 IQ_ISOIndexGet(iq_handle_t *handle);
MS_S32 IQ_ResolutionCheck(iq_handle_t *handle);
int IQ_ParamSetSwitch(iq_handle_t *handle, MS_U8 CHG_MOD, MS_U8 ip_ind);

void IspMidThreadWqFlush(IspMidThreadWqPool_t *pWorkPool);
void IspFrameCtxtRingBufFlush(RingBufHandle pHandle);
int DrvIsp_SetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, short unsigned int nFenceID);
RingBufHandle IspFrameCtxtRingBufCreate(unsigned int nElmUnitSize, unsigned int nNumElms);
void IspMidThreadWqInit(IspMidThreadWqPool_t *pWorkPool);
void IspFrameCtxtRingBufRelease(RingBufHandle pHandle);
void IspMidThreadWqDeinit(IspMidThreadWqPool_t *pWorkPool);
unsigned int DrvIsp_GetFrameDoneIrqsCnt(unsigned int nCh);
short unsigned int DrvIsp_GetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId);

IspMidHandle_t g_tIspMidHandler;
short unsigned int g_Ispmid_globallock_Inited;

unsigned int g_nIspSkipFuncFlag;

IspAlgoInputHandle g_IspAlgoInput;

static short unsigned int gu16CmdIspIdleFenceId;
static short unsigned int gu16CmdIspDmaFenceId;

int g_IspLoaclMhalCmdqAvailableID = -1;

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

static unsigned int g_Cus3ABypassMode;
int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize);

unsigned int g_nTempStartEarlyAeDoneNanoSec;

unsigned int g_nTempDoneEarlyAeDoneNanoSec;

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

inline unsigned int CameraIspGetCus3ABypass(void)
{
    return g_Cus3ABypassMode;
}

long long unsigned int CameraGetCurTime(CamOsTimeDiffUnit_e eUnit)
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

unsigned char CameraIsp_MaskVifInput(CameraMode_e eRunningMode, unsigned int nPipe, unsigned char u8MaskEn)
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

unsigned char CameraIsp_MaskIspInput(CameraMode_e eRunningMode, unsigned int nPipe, unsigned char u8MaskEn)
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

unsigned int CameraIsp_EnableIspRegShadow(CameraMode_e eRunningMode, unsigned int nPipe, unsigned char u8En)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (!hIsp)
        return -1;

    DrvIspEnableHwRegShadow(hIsp, nPipe, u8En);
    if (IspMid_IsEnableHdrPipe(eRunningMode))
        DrvIspEnableHwRegShadow(hIsp, nPipe + 1, u8En);

    return 0;
}

void IspMidRegWM(MHAL_CMDQ_CmdqInterface_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int uVal, short unsigned int Mask)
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
        volatile u32 *regAddr = (volatile u32 *)(IspGetRiuAddrBase() + (uBank << 9) + (uOffset << 2));
        u16 regVal = *regAddr;

        regVal = (regVal & ~Mask) | (uVal & Mask);
        *regAddr = regVal;
    }
}

short unsigned int IspReadRegWithBankAddr(unsigned int u32BankAddr)
{
    u32 ulCurAddr = IspGetRiuAddrBase() + ((u32BankAddr & 0xFFFFFF) << 1);
    u16 u16Value = *(volatile u16 *)ulCurAddr;

    return u16Value;
}

int CameraIsp_RegisterCallbackAPI(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    int iVar2;

    handle = DrvIsp_GetHandle();
    if ((pChData == NULL) || (handle == (ISP_DRV_HANDLE)0x0))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
        {
            CamOsPrintf("%s channel not exist\n",__FUNCTION__);
        }
    }
    else
    {
        iVar2 = DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_FRAME_START,FrameStartProc,&g_tIspMidHandler);
        if ((iVar2 == 0) && (iVar2 = DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_FRAME_DONE,FrameDoneProc,&g_tIspMidHandler), iVar2 == 0))
        {
            iVar2 = DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_ISP_AE_DONE,EarlyAeDoneProc,&g_tIspMidHandler);
            return -(u32)(iVar2 != 0);
        }
    }
    return -1;
}

int CameraIsp_UnRegisterCallbackAPI(IspMidChData_t *pChData)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;

    handle = DrvIsp_GetHandle();
    if ((pChData != NULL) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_FRAME_START,(DrvIspCallback)0x0,NULL);
        DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_FRAME_DONE,(DrvIspCallback)0x0,NULL);
        DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT,(DrvIspCallback)0x0,NULL);
        DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_AE_DONE,(DrvIspCallback)0x0,NULL);
        return 0;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
    {
        CamOsPrintf("%s channel not exist\n",__FUNCTION__);
    }
    return -1;
}

unsigned char IspMid_IsFrameMode(CameraMode_e eMode)
{
    u8 nRet = 0;

    if ((eMode == eFrameModeNoHDR) || (eMode == eFrameModeHDR) || (eMode == eFrameModeYUV))
        nRet = 1;

    return nRet;
}

unsigned char IspMid_IsEnableHdrPipe(CameraMode_e eMode)
{
    u8 nRet = 0;

    if ((eMode == eRealTimeModeHDR) || (eMode == eFrameModeHDR))
        nRet = 1;

    return nRet;
}

inline unsigned char IspMid_IsHdrType(CameraHDRType_e eHdrType)
{
    u8 nRet = 0;

    if ((eHdrType == eCameraHDRType_VC) || (eHdrType == eCameraHDRType_DOL) || (eHdrType == eCameraHDRType_EMB) || (eHdrType == eCameraHDRType_LI))
        nRet = 1;

    return nRet;
}

unsigned char IspMid_IsRGBIRType(SEN_RGBIR eRGBIRID)
{
    u8 nRet = 0;

    if (eRGBIRID < RGBIR_NONE)
        nRet = 1;

    return nRet;
}

unsigned char IspMid_IsPost3DNR(CameraMode_e eMode, CameraHDRType_e eHdrType)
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

unsigned char IspMid_IsYUV(CameraPixelFormat_e ePixelFmt, IspMidChData_t *pChData)
{
    u8 nRet = 0;

    if ((ePixelFmt == eCameraPixelFormat_YUYV) || (ePixelFmt == eCameraPixelFormat_NV12))
        nRet = 1;
    else if (pChData && pChData->tIspAttr.bIsDomainYUV)
        nRet = 1;

    return nRet;
}

unsigned char IspMid_IsGamma16to12Enable(CameraMode_e eMode, CameraHDRType_e eHdrType, CameraPixelFormat_e ePixelFmt)
{
    u8 nRet = 0;

    if (IspMid_IsEnableHdrPipe(eMode) || IspMid_IsHdrType(eHdrType) || (ePixelFmt == eCameraPixelFormat_Bayer16BPP))
        nRet = 1;

    return nRet;
}

inline unsigned char IspMid_IsSensorBindExist(unsigned int nSensorID)
{
    return nSensorID < 4;
}

static inline void _IspIqApplyShadow(ISP_DRV_HANDLE handle, DrvIspShd_t *pIspShd, CameraIqGroup_e eIqGroup, unsigned char bLoadAll, HalIspRegShadowPerFrame_t *pShdPerFrame)
{
    u32 uVar1;
    ISP_SHAD_ENUM BlkInd;
    u8 *puVar2;

    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1b) < 0)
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
LAB_00034e5a:
                        DrvIsp_ApplyShadow(handle,&pIspShd->Shd,pShdPerFrame,BlkInd);
                        *puVar2 = 0;
                        uVar1 = IspLogGetEn();
                        if ((int)(uVar1 << 0x1b) < 0)
                        {
                            CamOsPrintf("IspReg apply ID=%d\n",BlkInd);
                        }
                    }
                }
                else if (eIqGroup != eCameraIqGroup0_FE) goto LAB_00034e5a;
            }
            BlkInd = BlkInd + SHAD_NR3D;
            puVar2 = puVar2 + 1;
        } while (BlkInd != SHAD_ISP_BLKMAX);
    }
}

static void _CameraIsp_ApplyIQ(IspMidHandle_t *pIspMidHandler, unsigned int nChIndex, CameraIqGroup_e eIqGroup, unsigned int utIq_index, unsigned int utIqPerFrame_index)
{
    IspMidChData_t *pChData = pIspMidHandler->pChData[nChIndex];
    IqInfo_t *pIq = &pChData->tIq[utIq_index];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    MloadCmdqIf_t *pCmdqIF;
    void *pTempWdrBuf;
    u8 nLoadAllMode;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error! nCh %d\n", __FUNCTION__, 856, nChIndex);
        return;
    }

    if (!hIsp)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 863);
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
                pTempWdrBuf = IspMLoadConvertBuffAddr(I6B0_MLOAD_ID_WDR_LPF_BUF, &pIq->tIqOutput.tMload);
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

void Camera3DNR_GetConfigByLevel(unsigned int n3DnrLevel, unsigned int *pnDnrEngineToEnableNum, Isp3DNRCompressLevel_e *ptDnrEngineBitDepth)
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

static void Camera3DNR_SoftwareResetFor1stFrame(unsigned int u323dnr_level)
{
    ISP_DRV_HANDLE handle;
    u32 local_24;
    Isp3DNRCompressLevel_e tDnrBitDepth[2];

    handle = DrvIsp_GetHandle();
    tDnrBitDepth[0] = eIsp3DNRCompressLevel_0;
    local_24 = 1;
    tDnrBitDepth[1] = eIsp3DNRCompressLevel_0;
    Camera3DNR_GetConfigByLevel(u323dnr_level,&local_24,tDnrBitDepth);
    DrvIsp_DNREngineSoftwareResetFor1stFrame(handle,0,local_24 != 0);
}

void Camera3DNR_Enable(unsigned int n3DnrLevel)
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

unsigned char Camera3DNR_BlockWidth(unsigned char u8DramID, IspDNRDramRowMode_e RowMode, Isp3DNRCompressLevel_e BitDepth, unsigned int width)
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

int Camera3DNR_AllocateBuffer(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, CameraMemAlloctor_t *ptMemAlloc, unsigned int n3DnrLevel)
{
    u8 uVar1;
    u8 uVar2;
    u8 bVar3;
    MS_BOOL MVar4;
    u32 uVar5;
    int iVar6;
    u32 *puVar7;
    char *pcVar8;
    u16 uVar9;
    SEN_BAYER SVar10;
    u16 uVar11;
    u32 *puVar12;
    int iVar13;
    u8 *puVar14;
    u32 nReqSize;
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
LAB_00036bc6:
        iVar13 = -1;
    }
    else
    {
        Camera3DNR_GetConfigByLevel(n3DnrLevel,&local_40,tDnrBitDepth);
        uVar1 = DrvIsp_ReadDramId();
        uVar2 = IspMid_IsPost3DNR(ptIspAttr->eMode,ptIspAttr->eHdrType);
        if (uVar2 == 0)
        {
            uVar11 = ptIspAttr->u16InWidth;
            uVar9 = ptIspAttr->u16InHeight;
        }
        else
        {
            uVar11 = (u16)(ptIspAttr->tCrop).w;
            uVar9 = (u16)(ptIspAttr->tCrop).h;
        }
        ptDnrAttr->u16InWidth = uVar11;
        ptDnrAttr->u16InHeight = uVar9;
        SVar10 = ptIspAttr->eSnrBayerID;
        ptDnrAttr->eRowMode = eIspDNRDramRow_2K;
        ptDnrAttr->eBayerId = SVar10;
        ptDnrAttr->eBitDepth = tDnrBitDepth[0];
        bVar3 = Camera3DNR_BlockWidth(uVar1,eIspDNRDramRow_2K,tDnrBitDepth[0],(u32)uVar11);
        ptDnrAttr->ePreHistDS = E_ISP_DNR_PREHIST_DS_1_8;
        ptDnrAttr->eBlockWidth = (u32)bVar3;
        if (uVar1 == 0)
        {
            uVar1 = ' ';
        }
        else
        {
            uVar1 = '@';
        }
        ptDnrAttr->u8RefRdmaReqThrd = uVar1;
        ptDnrAttr->u8RefRdmaReqMax = uVar1;
        ptDnrAttr->u8RefWdmaReqThrd = uVar1;
        ptDnrAttr->u8RefWdmaReqMax = uVar1;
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
        puVar14 = &pChData->bChEnabled;
        puVar12 = &pChData->t3dnr_hist_buf[0].nPhysAddr;
        for (local_4c = 0; local_4c < local_40; local_4c = local_4c + 1)
        {
            ((FrameBufferInfo_t *)(puVar12 + -4))->nWidth = (u32)ptDnrAttr->u16InWidth;
            puVar12[-3] = (u32)ptDnrAttr->u16InHeight;
            puVar12[-2] = (u32)ptDnrAttr->u16InWidth;
            uVar5 = DrvIsp_3DNR_CalHistBufSize(ptDnrAttr);
            iVar13 = CameraAllocDmaBuffer (ptMemAlloc,"DNR_INFO1",uVar5,&local_3c,(u32 *)&local_38,&local_34,0);
            if (iVar13 == -1)
            {
                uVar5 = IspLogGetEn();
                if ((int)(uVar5 << 0x1e) < 0)
                {
                    pcVar8 = "[%s] Fail to allocate HIST buffer!!!!!\n";
LAB_00036ef0:
                    CamOsPrintf(pcVar8,__FUNCTION__);
                    return -1;
                }
                goto LAB_00036bc6;
            }
            puVar12[2] = uVar5;
            *puVar12 = local_3c;
            puVar12[-1] = (u32)local_38;
            puVar12[1] = local_34;
            if ((*puVar14 != 0) && (uVar5 != 0))
            {
                __memzero(local_38,uVar5);
            }
            ptDnrAttr->u32HistBaseAddr = local_34;
            puVar12[3] = (u32)ptDnrAttr->u16InWidth;
            puVar12[4] = (u32)ptDnrAttr->u16InHeight;
            puVar12[5] = (u32)ptDnrAttr->u16InWidth;
            if (ptDnrAttr->eDataMode == eIspDNRLinearMode)
            {
                iVar13 = 1;
            }
            else
            {
                iVar13 = 2;
            }
            uVar5 = DrvIsp_3DNR_CalRefBufSize(ptDnrAttr);
            if (uVar5 == 0) goto LAB_00036bc6;
            nReqSize = uVar5 * iVar13;
            iVar6 = CameraAllocDmaBuffer (ptMemAlloc,"DNR_INFO0",nReqSize,&local_3c,(u32 *)&local_38,&local_34,0) ;
            if (iVar6 == -1)
            {
                uVar5 = IspLogGetEn();
                if ((int)(uVar5 << 0x1e) < 0)
                {
                    pcVar8 = "[%s] Fail to allocate REF buffer!!!!!\n";
                    goto LAB_00036ef0;
                }
                goto LAB_00036bc6;
            }
            puVar12[9] = nReqSize;
            puVar12[7] = local_3c;
            puVar12[6] = (u32)local_38;
            puVar12[8] = local_34;
            if ((*puVar14 != 0) && (nReqSize != 0))
            {
                __memzero(local_38,nReqSize);
            }
            if (ptDnrAttr->eDataMode == eIspDNRLinearMode)
            {
                ptDnrAttr->u32RefBaseRdmaAddr[0] = local_34;
                ptDnrAttr->u32RefBaseWdmaAddr[0] = local_34;
            }
            else if (ptDnrAttr->bRingMode == 0)
            {
                ptDnrAttr->u32RefBaseWdmaAddr[0] = local_34;
                ptDnrAttr->u32RefBaseRdmaAddr[0] = local_34 + uVar5;
            }
            else
            {
                uVar5 = uVar5 + local_34;
                ptDnrAttr->u32RefBaseRdmaAddr[0] = local_34;
                ptDnrAttr->u32RefBaseWdmaAddr[0] = local_34;
                ptDnrAttr->u32RefBaseRdmaAddr[1] = uVar5;
                ptDnrAttr->u32RefBaseWdmaAddr[1] = uVar5;
                if (iVar13 == 2)
                {
                    ptDnrAttr->u32RefBaseRdmaAddr[2] = local_34;
                    ptDnrAttr->u32RefBaseWdmaAddr[2] = local_34;
                    ptDnrAttr->u32RefBaseRdmaAddr[3] = uVar5;
                    ptDnrAttr->u32RefBaseWdmaAddr[3] = uVar5;
                }
            }
            MVar4 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType);
            if (MVar4 != 0)
            {
                puVar12[10] = (u32)ptDnrAttr->u16InWidth;
                puVar12[0xb] = (u32)ptDnrAttr->u16InHeight;
                puVar12[0xc] = (u32)ptDnrAttr->u16InWidth;
                uVar5 = DrvIsp_MotionCalBufSize((u32)ptDnrAttr->u16InWidth,(u32)ptDnrAttr->u16InHeight);
                iVar13 = CameraAllocDmaBuffer (ptMemAlloc,"DNR_INFO2",uVar5 << 1,&local_3c,(u32 *)&local_38,&local_34, 0);
                if (iVar13 == -1)
                {
                    uVar5 = IspLogGetEn();
                    if ((int)(uVar5 << 0x1e) < 0)
                    {
                        pcVar8 = "[%s] Fail to allocate MOT buffer!!!!!\n";
                        goto LAB_00036ef0;
                    }
                    goto LAB_00036bc6;
                }
                puVar12[0x10] = uVar5 << 1;
                puVar12[0xe] = local_3c;
                puVar12[0xd] = (u32)local_38;
                puVar12[0xf] = local_34;
                if ((*puVar14 != 0) && (uVar5 != 0))
                {
                    __memzero(local_38,uVar5);
                }
                MVar4 = ptDnrAttr->bRingMode;
                puVar7 = (pChData->stMotionAttr).u32MotBaseWdmaAddr;
                *puVar7 = local_34;
                if (MVar4 == 0)
                {
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[0] = local_34 + uVar5;
                }
                else
                {
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[2] = local_34;
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[1] = uVar5 + local_34;
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[3] = uVar5 + local_34;
                    uVar5 = *puVar7;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[2] = local_34;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[0] = uVar5;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[1] = (pChData->stMotionAttr).u32MotBaseWdmaAddr[1];
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[3] = (pChData->stMotionAttr).u32MotBaseWdmaAddr[3];
                }
                uVar5 = IspLogGetEn();
                if ((int)(uVar5 << 0x1c) < 0)
                {
                    CamOsPrintf("Motion PhyL:0x%x, Virt:0x%x, MIU:0x%x\n",local_3c,local_38,local_34);
                }
            }
            MVar4 = DrvIsp_NE_IsSupported();
            if ((MVar4 != 0) && (MVar4 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType), MVar4 == 0))
            {
                puVar12[10] = (u32)ptDnrAttr->u16InWidth;
                puVar12[0xb] = (u32)ptDnrAttr->u16InHeight;
                puVar12[0xc] = (u32)ptDnrAttr->u16InWidth;
                uVar5 = DrvIsp_NE_CalBufSize((u32)ptDnrAttr->u16InWidth,(u32)ptDnrAttr->u16InHeight);
                iVar13 = CameraAllocDmaBuffer (ptMemAlloc,"DNR_INFO3",uVar5 << 1,&local_3c,(u32 *)&local_38,&local_34, 0);
                if (iVar13 == -1)
                {
                    uVar5 = IspLogGetEn();
                    if ((int)(uVar5 << 0x1e) < 0)
                    {
                        pcVar8 = "[%s] Fail to allocate NE buffer!!!!!\n";
                        goto LAB_00036ef0;
                    }
                    goto LAB_00036bc6;
                }
                puVar12[0x10] = uVar5 << 1;
                puVar12[0xe] = local_3c;
                puVar12[0xd] = (u32)local_38;
                puVar12[0xf] = local_34;
                if ((*puVar14 != 0) && (uVar5 != 0))
                {
                    __memzero(local_38,uVar5);
                }
                MVar4 = ptDnrAttr->bRingMode;
                puVar7 = (pChData->stMotionAttr).u32MotBaseWdmaAddr;
                *puVar7 = local_34;
                if (MVar4 == 0)
                {
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[0] = local_34 + uVar5;
                }
                else
                {
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[2] = local_34;
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[1] = uVar5 + local_34;
                    (pChData->stMotionAttr).u32MotBaseWdmaAddr[3] = uVar5 + local_34;
                    uVar5 = *puVar7;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[2] = local_34;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[0] = uVar5;
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[1] = (pChData->stMotionAttr).u32MotBaseWdmaAddr[1];
                    (pChData->stMotionAttr).u32MotBaseRdmaAddr[3] = (pChData->stMotionAttr).u32MotBaseWdmaAddr[3];
                }
                uVar5 = IspLogGetEn();
                if ((int)(uVar5 << 0x1c) < 0)
                {
                    CamOsPrintf("NE PhyL:0x%x, Virt:0x%x, MIU:0x%x\n",local_3c,local_38,local_34);
                }
            }
            puVar12 = puVar12 + 7;
        }
        iVar13 = 0;
    }
    return iVar13;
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

void Camera3DNR_Init(IspMidChData_t *pChData, IspDNRAttr_t *ptDnrAttr, IspInOutAttr_t *ptIspAttr, unsigned int n3DnrLevel)
{
    IspRotationType_e *pIVar1;
    u16 uVar2;
    u16 uVar3;
    u32 uVar4;
    IspMotionAttr_t *pIVar5;
    IspMotionAttr_t *pIVar6;
    MS_BOOL MVar7;
    u8 uVar8;
    ISP_DRV_HANDLE handle;
    u32 uVar9;
    u32 uVar10;
    u32 *puVar11;
    u32 *puVar12;
    IspRotationType_e IVar13;
    int iVar14;
    int iVar15;
    IspROTAttr_t *pIVar16;
    IspDNRBitDepth_e *pIVar17;
    int iVar18;
    int iVar19;
    IspMotionAttr_t *pIVar20;
    IspMotionAttr_t *pIVar21;
    IspROTAttr_t *pIVar22;
    u32 dnr_engine;
    u32 uVar23;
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
    if ((ptDnrAttr->eBitDepth == tDnrBitDepth[0]) && ((MVar7 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType), MVar7 == 0 || (ptDnrAttr->eDataMode == eIspDNRBlockMode))))
    {
        uVar8 = IspMid_IsPost3DNR(ptIspAttr->eMode,ptIspAttr->eHdrType);
        if (uVar8 == 0)
        {
            uVar9 = (u32)ptIspAttr->u16InWidth;
            uVar23 = (u32)ptIspAttr->u16InHeight;
        }
        else
        {
            uVar9 = (ptIspAttr->tCrop).w;
            uVar23 = (ptIspAttr->tCrop).h;
        }
        puVar11 = &pChData->t3dnr_hist_buf[0].nPhysAddr;
        for (dnr_engine = 0; dnr_engine < local_94; dnr_engine = dnr_engine + 1)
        {
            if (((((*puVar11 == 0) || (puVar11[7] == 0)) || (((FrameBufferInfo_t *)(puVar11 + -4))->nWidth < uVar9)) || ((puVar11[-3] < uVar23 || (puVar11[3] < uVar9)))) || (puVar11[4] < uVar23))
            {
                uVar10 = IspLogGetEn();
                if ((int)(uVar10 << 0x1e) < 0)
                {
                    CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x57e);
                }
            }
            else
            {
                DrvIsp_DNREngineInit(handle,dnr_engine,ptDnrAttr);
            }
            puVar11 = puVar11 + 7;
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
                uVar8 = IspMid_IsPost3DNR(ptIspAttr->eMode,ptIspAttr->eHdrType);
                iVar18 = 0;
                if (uVar8 == 0)
                {
                    iVar19 = 0;
                }
                else
                {
                    iVar19 = 3;
                }
                do
                {
                    iVar14 = iVar19 + 1;
                    iVar15 = iVar18 + 4;
                    if (iVar14 == 4)
                    {
                        iVar14 = 0;
                    }
                    *(u32 *)((int)stRotAttr.u32BaseAddr + iVar18) = ptDnrAttr->u32RefBaseWdmaAddr[iVar19];
                    iVar19 = iVar14;
                    iVar18 = iVar15;
                } while (iVar15 != 0x10);
            }
        }
        pChData->stRotAttr = stRotAttr;
        DrvIsp_ROTEngineInit(handle,&stRotAttr);
        MVar7 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType);
        stMottionAttr.bRingMode = ptDnrAttr->bRingMode;
        if ((MVar7 != 0) && (stMottionAttr.bRingMode == 0))
        {
            uVar9 = ptDnrAttr->u32RefBaseRdmaAddr[0];
            ptDnrAttr->u32RefBaseRdmaAddr[0] = ptDnrAttr->u32RefBaseWdmaAddr[0];
            ptDnrAttr->u32RefBaseWdmaAddr[0] = uVar9;
        }
        stMottionAttr.u8WdmaMiuReqNum = ' ';
        stMottionAttr.bDnrEnable = local_94 != 0;
        stMottionAttr.u8RdmaMiuReqNum = ' ';
        stMottionAttr.eRotType = ptIspAttr->eIspRotType;
        stMottionAttr.u16InWidth = ptDnrAttr->u16InWidth;
        stMottionAttr.u16InHeight = ptDnrAttr->u16InHeight;
        stMottionAttr.u8WdmaMiuReqCycle = '@';
        stMottionAttr.u8RdmaMiuReqCycle = '@';
        if (stMottionAttr.bRingMode == 0)
        {
            stMottionAttr.u32MotBaseWdmaAddr[0] = (pChData->stMotionAttr).u32MotBaseWdmaAddr[0];
            stMottionAttr.u32MotBaseRdmaAddr[0] = (pChData->stMotionAttr).u32MotBaseRdmaAddr[0];
        }
        else
        {
            puVar11 = (pChData->stMotionAttr).u32MotBaseRdmaAddr + 3;
            puVar12 = (u32 *)&(pChData->stMotionAttr).u16InWidth;
            iVar18 = 0;
            do
            {
                puVar11 = puVar11 + 1;
                iVar19 = iVar18 + 4;
                *(u32 *)((int)stMottionAttr.u32MotBaseWdmaAddr + iVar18) = *puVar11;
                puVar12 = puVar12 + 1;
                *(u32 *)((int)stMottionAttr.u32MotBaseRdmaAddr + iVar18) = *puVar12;
                iVar18 = iVar19;
            } while (iVar19 != 0x10);
        }
        pChData->stMotionAttr = stMottionAttr;
        DrvIsp_MotionEngineInit(handle,&stMottionAttr);
        MVar7 = DrvIsp_RotEngineIsEnable(ptIspAttr->eIspRotType);
        if ((MVar7 != 0) && (stMottionAttr.bRingMode == 0))
        {
            uVar9 = (pChData->stMotionAttr).u32MotBaseRdmaAddr[0];
            (pChData->stMotionAttr).u32MotBaseRdmaAddr[0] = (pChData->stMotionAttr).u32MotBaseWdmaAddr[0];
            (pChData->stMotionAttr).u32MotBaseWdmaAddr[0] = uVar9;
        }
        DrvIsp_NE_EngineInit(handle,&stRotAttr,&stMottionAttr);
    }
    else
    {
        uVar9 = IspLogGetEn();
        if ((int)(uVar9 << 0x1e) < 0)
        {
            CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x55f);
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
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (pOpenAttr && pChData && !pChData->tHwStatisticsBufPoolInfo.nMiuAddr && !pChData->hHwStatisticsBufPoolHandler)
    {
        u32 nPhysAddr = 0, nVirtAddr = 0, nMiuAddr = 0;
        u16 u16StatisticsBuffNum = 2;
        u32 nReqSize;
        u8 u8CacheEn = pOpenAttr->ptMemAlloc != NULL;
        u32 u32HwBufSizeAligned;

        memset(&pChData->tRefStatisticsBuf, 0, sizeof(pChData->tRefStatisticsBuf));
        u32HwBufSizeAligned = (DrvIsp_HWBufferAllocSize() + 15) / 16 * 16;
        nReqSize = u32HwBufSizeAligned * u16StatisticsBuffNum;
        if (CameraAllocDmaBuffer(pOpenAttr->ptMemAlloc, "ISP_STATIS", nReqSize, &nPhysAddr, &nVirtAddr, &nMiuAddr, u8CacheEn))
        {
            memset(&pChData->tHwStatisticsBufPoolInfo, 0, sizeof(pChData->tHwStatisticsBufPoolInfo));
            CamOsPanic("CameraIsp_StatisticsAllocateBuffer Fail by ISP_STAT is NULL; BUG_ON(1)");
            return -1;
        }
        memset((void *)nVirtAddr, 0, nReqSize);
        DrvIsp_StatisticsMloadMiuSel(hIsp, nMiuAddr >= GetMiuSelBoundry() ? 1 : 0);
        pChData->tHwStatisticsBufPoolInfo.nWidth = 0;
        pChData->tHwStatisticsBufPoolInfo.nHeight = 0;
        pChData->tHwStatisticsBufPoolInfo.nPitch = 0;
        pChData->tHwStatisticsBufPoolInfo.nVirt = nVirtAddr;
        pChData->tHwStatisticsBufPoolInfo.nPhysAddr = nPhysAddr;
        pChData->tHwStatisticsBufPoolInfo.nMiuAddr = nMiuAddr;
        pChData->tHwStatisticsBufPoolInfo.nBufSize = nReqSize;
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
        return 0;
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

void CameraIsp_3A_FrameCntInit(IspMidChData_t *pChData, unsigned int nSerialCh)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uStack_14;
    Cus3AEnable_t stCus3AEn;

    if (pChData != NULL)
    {
        uVar1 = (pChData->tSrInfo).nAEGainDelay;
        uVar3 = (pChData->tSrInfo).nAEShutterDelay;
        uVar2 = uVar3;
        if (uVar3 < uVar1)
        {
            uVar2 = uVar1;
        }
        if (uVar2 == 0)
        {
            (pChData->tIsp_3A_FrameCnt).uShutterFrmCntDiff = 0;
            (pChData->tIsp_3A_FrameCnt).uGainFrmCntDiff = 0;
            uVar3 = 1;
        }
        else
        {
            (pChData->tIsp_3A_FrameCnt).uShutterFrmCntDiff = uVar2 - uVar3;
            uVar3 = uVar2 - 1;
            (pChData->tIsp_3A_FrameCnt).uGainFrmCntDiff = uVar2 - uVar1;
        }
        (pChData->tIsp_3A_FrameCnt).uIspGainFrmCntDiff = uVar3;
        (pChData->tIsp_3A_FrameCnt).uApplyIQFrmCntDiff = 1;
        uStack_14 = nSerialCh;
        CameraIsp_GetStatusCus3A(nSerialCh,&stCus3AEn);
        (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoIq = 1;
        (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountSetShutter = 1;
        (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAe = 7;
        (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAwb = 7;
        (pChData->tIsp_3A_FrameCnt).nISP3AFramePeriodTotal = 3;
        (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountShadowFrameStart = 2;
        (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountShadowFrameEnd = 2;
        (pChData->tIsp_3A_FrameCnt).nIsp3AFrameCountDoAwbPerFrames = 3;
        (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountSetGain = 1;
        pChData->u32ApplyIQFsCnt = 0;
        pChData->u32ApplyIQFsLostCnt = 0;
        pChData->u32ApplyIQFeCnt = 0;
        pChData->u32ApplyIQFeLostCnt = 0;
        pChData->u32MloadProcCnt = 0;
        pChData->u32MloadLostCnt = 0;
    }
}

int CameraIspAlgo_GetAeHdrModeBySensorGainShutter(unsigned int u32ae_gain_ctl_num, unsigned int u32ae_shutter_ctl_num, unsigned char eRunningMode, unsigned char *pu8hdr_mode)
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

int CameraIspAlgo_DoHdrLinearAeConversion(unsigned int nVifCh, CameraMode_e eMode, IspMidChData_t *pChData, SensorShutterInfo_t *ptSensorShutterInfo, unsigned int nSnrGainMin, unsigned int nSnrGainMax)
{
    AeInfo_t *pAe;
    SensorShutterInfo_t tSensorLongShutterInfo;
    u32 nSnrLongGainMin, nSnrLongGainMax;
    ISP_AE_HDR_Linear_Conversion_Input_t tAeConversionInput;
    ISP_AE_HDR_Linear_Conversion_Output_t tAeConversionOutput;

    if (!pChData || !ptSensorShutterInfo)
    {
        ISPMID_DBG("%s, line:%d error!\n", __FUNCTION__, 1894);
        return -1;
    }

    if (nVifCh > 16)
    {
        ISPMID_DBG("%s, line:%d error!\n", __FUNCTION__, 1900);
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

void CameraIspAlgo_3A_IQ_Init(IspMidChData_t *pChData, unsigned int nSerialCh, SensorShutterInfo_t *pShutterInfo, unsigned int GainMinInfo, unsigned int GainMaxInfo, unsigned int IspGainMax, short unsigned int IQWidth, short unsigned int IQHeight, short unsigned int Rgain, short unsigned int Ggain, short unsigned int Bgain)
{
    static const u32 au32Init6f8c[] = {0x1, 0x0, 0x0, 0x0, 0x0, 0x10, 0x0, 0x0, 0x10, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0xa, 0x2d, 0x3f, 0x47, 0x96, 0xc8, 0x0, 0x0};
    u8 uVar2;
    u32 uVar3;
    u32 uVar4;
    int iVar5;
    AeHandle pvVar6;
    AwbHandle pvVar7;
    IqCfgHandle pvVar8;
    void *pvVar9;
    IqInfo_t *__dest;
    u64 uVar10;
    u16 local_138[2];
    u32 local_134;
    SensorShutterInfo_t ShutterHdrLongInfo;
    IQDEBUG_t tTempInitIqDbg;
    AeInitParam_t tAeInit;

    memcpy(&tTempInitIqDbg,au32Init6f8c,0x98);
    if (pChData == NULL)
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch data:NULL\n",__FUNCTION__);
        }
        goto LAB_0003ac90;
    }
    tAeInit.FNx10 = 0x12;
    tAeInit.Size = 0x5c;
    tAeInit.fps = 0x1e;
    tAeInit.isp_gain = 0x400;
    tAeInit.sensor_gain = 0x400;
    tAeInit.sensor_id[0] = 0;
    tAeInit.shutter = 300;
    tAeInit.isp_gain_max = IspGainMax;
    uVar3 = CameraIsp_GetVifChBySensorId(pChData->nSensorID);
    uVar2 = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
    if (uVar2 == 0)
    {
        tAeInit.sensor_gain_max = GainMaxInfo;
        tAeInit.shutterHDRShort_min = 0;
        tAeInit.shutter_min = (u16)(pShutterInfo->min / 1000);
        ShutterHdrLongInfo.max = pShutterInfo->max;
        tAeInit.shutter_step = pShutterInfo->step;
        tAeInit.shutterHDRShort_step = 0;
        tAeInit.shutterHDRShort_max = 0;
        tAeInit.sensor_gainHDRShort_max = 0;
        tAeInit.sensor_gain_min = (u16)GainMinInfo;
        tAeInit.sensor_gainHDRShort_min = tAeInit.shutterHDRShort_min;
    }
    else
    {
        uVar4 = DrvIsp_Vif_GetHdrChOffset();
        iVar5 = DrvSensorGetShutterInfo(uVar4 + uVar3,&ShutterHdrLongInfo);
        if (iVar5 != 0) goto LAB_0003ac90;
        uVar4 = DrvIsp_Vif_GetHdrChOffset();
        iVar5 = DrvSensorGetAEMinMaxGain(uVar4 + uVar3,(u32 *)local_138,&local_134);
        if (iVar5 != 0) goto LAB_0003ac90;
        tAeInit.sensor_gain_max = local_134;
        tAeInit.shutter_min = (u16)(ShutterHdrLongInfo.min / 1000);
        tAeInit.shutter_step = ShutterHdrLongInfo.step;
        tAeInit.sensor_gainHDRShort_max = GainMaxInfo;
        tAeInit.shutterHDRShort_min = (u16)(pShutterInfo->min / 1000);
        tAeInit.shutterHDRShort_max = pShutterInfo->max / 1000;
        tAeInit.shutterHDRShort_step = pShutterInfo->step;
        tAeInit.sensor_gain_min = local_138[0];
        tAeInit.sensor_gainHDRShort_min = (u16)GainMinInfo;
    }
    tAeInit.shutter_max = ShutterHdrLongInfo.max / 1000;
    (pChData->tAe).tAeDbg.AE_DEBUG_ENABLE_AE = 1;
    g_IspAlgoInput.ae.tAEDebug = &(pChData->tAe).tAeDbg;
    (pChData->tAe).tAeDbg.AE_DEBUG_LEVEL = 0;
    g_IspAlgoInput.ae.AvgBlkX = (u32)(pChData->tIspAttr).tAeWin.u2BlkNum_x;
    g_IspAlgoInput.ae.AvgBlkY = (u32)(pChData->tIspAttr).tAeWin.u2BlkNum_y;
    (pChData->tAe).tAeOutput.ShutterHDR = 0x1e;
    (pChData->tAe).tAeOutput.FNx10 = 0x12;
    (pChData->tAe).tAeOutput.CurYx10 = 100;
    (pChData->tAe).tAeOutput.Shutter = 300;
    (pChData->tAe).tAeOutput.SensorGain = 0x400;
    (pChData->tAe).tAeOutput.IspGain = 0x400;
    (pChData->tAe).tAeOutput.SensorGainHDR = 0x400;
    (pChData->tAe).tAeOutput.IspGainHDR = 0x400;
    pvVar6 = AeInit(pChData->sIspCfgDbgHnd,&tAeInit,&g_IspAlgoInput.ae,&(pChData->tAe).tAeOutput);
    g_IspAlgoInput.awb.tAWBDebug = &(pChData->tAwb).tAwbDbg;
    (pChData->tAwb).tAwbDbg.AWB_DEBUG_LEVEL = 0;
    (pChData->tAwb).tAwbDbg.AWB_DEBUG_AWB_ENABLE = 1;
    (pChData->tAe).hAe = pvVar6;
    if ((((u32)(Rgain - 0x400) < 0x1c00) && ((u32)(Ggain - 0x400) < 0x1c00)) && ((u32)(Bgain - 0x400) < 0x1c00))
    {
        if (0x1ffe < Rgain)
        {
            Rgain = 0x1fff;
        }
        if (0x1ffe < Ggain)
        {
            Ggain = 0x1fff;
        }
        g_IspAlgoInput.awb.InitRgain = Rgain;
        g_IspAlgoInput.awb.InitGgain = Ggain;
        g_IspAlgoInput.awb.InitBgain = Bgain;
        if (0x1ffe < Bgain)
        {
            g_IspAlgoInput.awb.InitBgain = 0x1fff;
        }
    }
    else
    {
        g_IspAlgoInput.awb.InitRgain = 0x400;
        g_IspAlgoInput.awb.InitGgain = 0x400;
        g_IspAlgoInput.awb.InitBgain = 0x400;
    }
    pvVar7 = AwbInit(pChData->sIspCfgDbgHnd,&g_IspAlgoInput.awb,&(pChData->tAwb).tAwbOutput);
    (pChData->tAwb).hAwb = pvVar7;
    pChData->ntIq_active_index = 0;
    g_IspAlgoInput.iq.tIQDebug = memcpy(&pChData->tIq[0].tIqDbg,&tTempInitIqDbg,0x98);
    g_IspAlgoInput.iq.nSize = 0x80;
    g_IspAlgoInput.iq.nTotalGain = 0x400;
    g_IspAlgoInput.iq.nIspGain = (pChData->tAe).tAeOutput.IspGain;
    g_IspAlgoInput.iq.nIspGainHDR = (pChData->tAe).tAeOutput.IspGainHDR;
    g_IspAlgoInput.iq.nAwbRx1024 = 0x400;
    g_IspAlgoInput.iq.nAwbGx1024 = 0x400;
    g_IspAlgoInput.iq.nChipTemp = 0x24;
    g_IspAlgoInput.iq.nSensorTemp = 0x24;
    g_IspAlgoInput.iq.nColorTemp = 0x16a8;
    g_IspAlgoInput.iq.nCropSizeW = (u32)IQWidth;
    g_IspAlgoInput.iq.nAwbBx1024 = 0x400;
    g_IspAlgoInput.iq.nWdrRatiox1024 = 0x400;
    g_IspAlgoInput.iq.nCropSizeH = (u32)IQHeight;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[0] = 0x400;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[4] = 0x400;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[8] = 0x400;
    g_IspAlgoInput.iq.pNE0 = &pChData->IqNE0;
    g_IspAlgoInput.iq.nIrindex = 0;
    g_IspAlgoInput.iq.nAvgBlkX = 0x10;
    g_IspAlgoInput.iq.nAvgBlkY = 0x10;
    g_IspAlgoInput.iq.tAvgs = NULL;
    g_IspAlgoInput.iq.pHdrStats = NULL;
    g_IspAlgoInput.iq.nMultiLS_CaliCCMUpdate = MS_FALSE;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[1] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[2] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[3] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[5] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[6] = 0;
    g_IspAlgoInput.iq.nMultiLS_CaliCCM[7] = 0;
    g_IspAlgoInput.iq.pDefog = &pChData->Defog;
    g_IspAlgoInput.iq.pHDRDyn = &pChData->IqHDR;
    uVar2 = IspMid_IsRGBIRType((pChData->tIspAttr).eSnrRgbIrId);
    if (uVar2 == 0)
    {
        uVar2 = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
        if (uVar2 == 0)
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
    pvVar8 = IqInit(pChData->sIspCfgDbgHnd,&g_IspAlgoInput.iq,&pChData->tIq[0].tIqOutput);
    pChData->tIq[0].hIq = pvVar8;
    __memzero(&pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.Shd.wbg,0x28);
    uVar3 = pChData->ntIq_active_index;
    pChData->tIq[uVar3].tIqOutput.tIsp.Shd.wbg.r_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nRgain;
    pChData->tIq[uVar3].tIqOutput.tIsp.Shd.wbg.gr_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nGrgain;
    pChData->tIq[uVar3].tIqOutput.tIsp.Shd.wbg.gb_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nGbgain;
    pChData->tIq[uVar3].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nBgain;
    uVar10 = (u64)((u32)(uVar3 + 1) % (u32)(3)) << 32;
    __dest = pChData->tIq + (int)(uVar10 >> 0x20);
    do
    {
        pvVar9 = memcpy(__dest,pChData->tIq + pChData->ntIq_active_index,0x7310);
        __dest = (IqInfo_t *)((int)pvVar9 + 0x7310);
    } while (__dest != (IqInfo_t *)&pChData->sIspCfgDbgHnd);
LAB_0003ac90:
    if (0)
    {
    }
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

inline void CameraIspAlgo_SnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
}

inline void CameraIspAlgo_RoseSnrEarlyInitParam(CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData)
{
}

void CameraIspAlgo_IQ_SizeConfig(unsigned int nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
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

static int CameraIspAlgo_WDR_ReleaseBuffer(IspMidChData_t *pChData)
{
    if ((pChData->tIspWdrBuf).nMiuAddr != 0)
    {
        CameraFreeDmaBuffer((pChData->tIspWdrBuf).nPhysAddr,(pChData->tIspWdrBuf).nVirt, (pChData->tIspWdrBuf).nBufSize);
    }
    __memzero(&pChData->tIspWdrBuf,0x1c);
    return 0;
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

void CameraIspAlgo_3A_IQ_Config(unsigned int nSerialCh, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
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

inline void CameraIspAlgo_3A_IQ_LoadApiBin(unsigned int nSerialCh)
{
}

void CameraIspAlgo_DoAe(ISP_DRV_HANDLE isp_drv_handle, IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    AeInfo_t *pAe = &pChData->tAe;
    AeInput_t *ptAeInput = &g_IspAlgoInput.ae;
    static unsigned int bkfps = 0;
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

void CameraIspAlgo_DoIq(IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    u8 uVar1;
    u32 uVar2;
    u32 uVar3;
    u16 *puVar4;
    u16 *puVar5;

    if (pChData == NULL)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch data:NULL\n",__FUNCTION__);
            return;
        }
    }
    else
    {
        uVar2 = pChData->ntIq_active_index;
        if (((((0x1fff < (pChData->tAwb).tAwbOutput.tGain.nRgain) || (0x1fff < (pChData->tAwb).tAwbOutput.tGain.nGrgain)) || (0x1fff < (pChData->tAwb).tAwbOutput.tGain.nGbgain)) || (0x1fff < (pChData->tAwb).tAwbOutput.tGain.nBgain)) && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1f) < 0))
        {
            CamOsPrintf("[%s] Gain out of range\n",__FUNCTION__);
        }
        __memzero(&pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg,0x28);
        pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.r_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nRgain;
        pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.gr_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nGrgain;
        pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.gb_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nGbgain;
        pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nBgain;
        g_IspAlgoInput.iq.nSize = 0x80;
        g_IspAlgoInput.iq.nFrameCount = (u32)pChData->nFrameCount;
        g_IspAlgoInput.iq.nBV = (pChData->tAe).tAeOutput.i4BVx16384;
        g_IspAlgoInput.iq.nGMBlendRatio = (pChData->tAe).tAeOutput.GMBlendRatio;
        g_IspAlgoInput.iq.nTotalGain = (pChData->tAe).tAeOutput.IspGain * (pChData->tAe).tAeOutput.SensorGain + 0x200 >> 10;
        g_IspAlgoInput.iq.nIspGain = (pChData->tAe).tAeOutput.IspGain;
        g_IspAlgoInput.iq.nIspGainHDR = (pChData->tAe).tAeOutput.IspGainHDR;
        g_IspAlgoInput.iq.nChipTemp = ms_get_temp();
        g_IspAlgoInput.iq.nSensorTemp = 0x24;
        g_IspAlgoInput.iq.nColorTemp = (u32)(pChData->tAwb).tAwbOutput.nColorTmp;
        g_IspAlgoInput.iq.nCropSizeW = (u32)(pChData->tIspAttr).u16IQWidth;
        g_IspAlgoInput.iq.nAwbRx1024 = (u32)(pChData->tAwb).tAwbOutput.tGain.nRgain;
        g_IspAlgoInput.iq.nCropSizeH = (u32)(pChData->tIspAttr).u16IQHeight;
        g_IspAlgoInput.iq.nAwbGx1024 = (u32)(pChData->tAwb).tAwbOutput.tGain.nGrgain;
        g_IspAlgoInput.iq.nAvgBlkX = 0x10;
        g_IspAlgoInput.iq.nAwbBx1024 = (u32)(pChData->tAwb).tAwbOutput.tGain.nBgain;
        g_IspAlgoInput.iq.nAvgBlkY = 0x10;
        g_IspAlgoInput.iq.nWdrRatiox1024 = 0x400;
        g_IspAlgoInput.iq.nIrindex = 0;
        g_IspAlgoInput.iq.nDegree = 0;
        if (ptStats == NULL)
        {
            g_IspAlgoInput.iq.tAvgs = NULL;
        }
        else
        {
            g_IspAlgoInput.iq.tAvgs = ptStats->pAE0;
        }
        g_IspAlgoInput.iq.pHdrStats = NULL;
        g_IspAlgoInput.iq.nMultiLS_CaliCCMUpdate = (pChData->tAwb).tAwbOutput.nMultiLS_CaliCCMUpdate;
        for (uVar3 = 0; uVar3 < 9; uVar3++)
            g_IspAlgoInput.iq.nMultiLS_CaliCCM[uVar3] = pChData->tAwb.tAwbOutput.nMultiLS_CaliCCM[uVar3];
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
        g_IspAlgoInput.iq.tIQDebug = &pChData->tIq[pChData->ntIq_active_index].tIqDbg;
        g_IspAlgoInput.iq.pNE0 = &pChData->IqNE0;
        g_IspAlgoInput.iq.pDefog = &pChData->Defog;
        g_IspAlgoInput.iq.pHDRDyn = &pChData->IqHDR;
        if ((int)(pChData->nCtrlFlag << 0x1f) < 0)
        {
            DoIq(pChData->tIq[uVar2].hIq,&g_IspAlgoInput.iq,&pChData->tIq[uVar2].tIqOutput);
            return;
        }
    }
}

void CameraIspAlgo_DoIqPerFrame(IspMidChData_t *pChData, IspAllStats_t *ptStats)
{
    u8 uVar1;
    u32 uVar2;
    u32 uVar3;
    u16 *puVar4;
    u16 *puVar5;

    if (pChData == NULL)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch data:NULL\n",__FUNCTION__);
            return;
        }
    }
    else
    {
        uVar2 = pChData->ntIq_active_index;
        if (((((0x1fff < (pChData->tAwb).tAwbOutput.tGain.nRgain) || (0x1fff < (pChData->tAwb).tAwbOutput.tGain.nGrgain)) || (0x1fff < (pChData->tAwb).tAwbOutput.tGain.nGbgain)) || (0x1fff < (pChData->tAwb).tAwbOutput.tGain.nBgain)) && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1f) < 0))
        {
            CamOsPrintf("[%s] Gain out of range\n",__FUNCTION__);
        }
        __memzero(&pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg,0x28);
        pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.r_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nRgain;
        pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.gr_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nGrgain;
        pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.gb_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nGbgain;
        pChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)(pChData->tAwb).tAwbOutput.tGain.nBgain;
        g_IspAlgoInput.iq.nSize = 0x80;
        g_IspAlgoInput.iq.nBV = (pChData->tAe).tAeOutput.i4BVx16384;
        g_IspAlgoInput.iq.nGMBlendRatio = (pChData->tAe).tAeOutput.GMBlendRatio;
        g_IspAlgoInput.iq.nFrameCount = (u32)pChData->nFrameCount;
        g_IspAlgoInput.iq.nTotalGain = (pChData->tAe).tAeOutput.IspGain * (pChData->tAe).tAeOutput.SensorGain + 0x200 >> 10;
        g_IspAlgoInput.iq.nIspGain = (pChData->tAe).tAeOutput.IspGain;
        g_IspAlgoInput.iq.nIspGainHDR = (pChData->tAe).tAeOutput.IspGainHDR;
        g_IspAlgoInput.iq.nChipTemp = ms_get_temp();
        g_IspAlgoInput.iq.nSensorTemp = 0x24;
        g_IspAlgoInput.iq.nColorTemp = (u32)(pChData->tAwb).tAwbOutput.nColorTmp;
        g_IspAlgoInput.iq.nCropSizeW = (u32)(pChData->tIspAttr).u16IQWidth;
        g_IspAlgoInput.iq.nAwbRx1024 = (u32)(pChData->tAwb).tAwbOutput.tGain.nRgain;
        g_IspAlgoInput.iq.nCropSizeH = (u32)(pChData->tIspAttr).u16IQHeight;
        g_IspAlgoInput.iq.nAwbGx1024 = (u32)(pChData->tAwb).tAwbOutput.tGain.nGrgain;
        g_IspAlgoInput.iq.nAvgBlkX = 0x10;
        g_IspAlgoInput.iq.nAwbBx1024 = (u32)(pChData->tAwb).tAwbOutput.tGain.nBgain;
        g_IspAlgoInput.iq.nAvgBlkY = 0x10;
        g_IspAlgoInput.iq.nWdrRatiox1024 = 0x400;
        g_IspAlgoInput.iq.nIrindex = 0;
        g_IspAlgoInput.iq.nDegree = 0;
        if (ptStats == NULL)
        {
            g_IspAlgoInput.iq.tAvgs = NULL;
        }
        else
        {
            g_IspAlgoInput.iq.tAvgs = ptStats->pAE0;
        }
        g_IspAlgoInput.iq.pHdrStats = NULL;
        g_IspAlgoInput.iq.nMultiLS_CaliCCMUpdate = (pChData->tAwb).tAwbOutput.nMultiLS_CaliCCMUpdate;
        for (uVar3 = 0; uVar3 < 9; uVar3++)
            g_IspAlgoInput.iq.nMultiLS_CaliCCM[uVar3] = pChData->tAwb.tAwbOutput.nMultiLS_CaliCCM[uVar3];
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
        g_IspAlgoInput.iq.tIQDebug = &pChData->tIq[pChData->ntIq_active_index].tIqDbg;
        g_IspAlgoInput.iq.pNE0 = &pChData->IqNE0;
        g_IspAlgoInput.iq.pDefog = &pChData->Defog;
        g_IspAlgoInput.iq.pHDRDyn = &pChData->IqHDR;
        if ((int)(pChData->nCtrlFlag << 0x1f) < 0)
        {
            DoIqPerFrame(pChData->tIq[uVar2].hIq,&g_IspAlgoInput.iq,&pChData->tIq[uVar2].tIqOutput);
            return;
        }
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

void CameraIspAlgo_UpdateIQ(IspMidChData_t *pChData, IspAllStats_t *ptStats, unsigned int u32FrameNum)
{
    u8 uVar1;
    u16 uVar2;
    ISP_DRV_HANDLE isp_drv_handle;
    u32 uVar3;
    int nMloadId;
    void *__src;
    void *__dest;
    size_t __n;
    u32 uVar4;
    int iVar5;
    u8 *puVar6;
    u8 *puVar7;
    u8 *puVar8;
    int iVar9;
    u8 *puVar10;
    IqInfo_t *pIVar11;
    u32 uVar12;
    u32 uVar13;
    u64 uVar14;

    isp_drv_handle = DrvIsp_GetHandle();
    if (((pChData == NULL) || (pChData->bChEnabled == 0)) || (ptStats == NULL))
    {
        uVar3 = IspLogGetEn();
        if (uVar3 & 0x2)
        {
            CamOsPrintf("%s, ch data:%p\n","CameraIspAlgo_UpdateIQ",pChData);
            return;
        }
    }
    else
    {
        if (isp_drv_handle != (ISP_DRV_HANDLE)0x0)
        {
            if ((pChData->tIsp_3A_FrameCnt).nIsp3AFrameCountDoAwbPerFrames <= u32FrameNum)
            {
                (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAwb = 4;
            }
            uVar14 = (u64)((u32)(u32FrameNum) % (u32)((pChData->tIsp_3A_FrameCnt).nISP3AFramePeriodTotal)) << 32;
            uVar3 = (u32)(uVar14 >> 0x20);
            uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
            if (uVar1 == 1)
            {
                if ((1 << (uVar3 & 0xff) & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoIq) != 0)
                {
                    uVar14 = (u64)((u32)(pChData->ntIq_active_index + 1) % (u32)(3)) << 32;
                    uVar4 = (u32)(uVar14 >> 0x20);
                    pChData->ntIq_active_index = uVar4;
                    if (uVar4 == 0)
                    {
                        pIVar11 = pChData->tIq + 2;
                    }
                    else
                    {
                        pIVar11 = (IqInfo_t *)((int)pChData + (uVar4 - 1) * 0x7310 + 0x170);
                    }
                    memcpy(&pChData->tIq[uVar4].tIqOutput,&pIVar11->tIqOutput,0x4578);
                    pChData->tIq[uVar4].tIqOutput.nColorToGrayFlag = (pIVar11->tIqOutput).nColorToGrayFlag;
                    pChData->tIq[uVar4].tIqOutput.nGrayToColorFlag = (pIVar11->tIqOutput).nGrayToColorFlag;
                    pChData->tIq[uVar4].tIqOutput.u16HDRExpRatio = (pIVar11->tIqOutput).u16HDRExpRatio;
                    uVar12 = pChData->ntIq_active_index;
                    __memzero(pChData->tIq[uVar12].tIqOutput.tIsp.dirtyShd,0x2e);
                    iVar9 = 0;
                    do
                    {
                        iVar5 = 0;
                        puVar8 = pChData->tIq[uVar12].tIqOutput.tIsp.dirty + 0x2d;
                        do
                        {
                            puVar8++;
                            iVar5++;
                            *puVar8 = puVar8[iVar9 + uVar12 * -0x7310] | *puVar8;
                        } while (iVar5 != 0x2e);
                        iVar9 += 0x7310;
                    } while (iVar9 != 0x15930);
                    puVar8 = pChData->tIq[0].tIqOutput.tMload.dirty + 5;
                    __memzero(pChData->tIq[uVar12].tIqOutput.tMload.dirtyShd,6);
                    do
                    {
                        puVar6 = puVar8;
                        puVar10 = pChData->tIq[uVar12].tIqOutput.tMload.dirtyShd;
                        for (uVar13 = 0; iVar9 = IspMLoadGetMaxShdId(), uVar13 < iVar9 + 1U; uVar13 = uVar13 + 1 )
                        {
                            puVar6++;
                            *puVar10 = *puVar10 | *puVar6;
                            puVar10++;
                        }
                        puVar8 += 0x7310;
                    } while (puVar8 != (u8 *)((int)pChData[1].tIq[0].tIqOutput.tMload.Shd.i6b0_gain_alsc + 0x265));
                    iVar9 = IspMLoadGetMaxShdId();
                    puVar8 = pChData->tIq[uVar4].tIqOutput.tMload.dirty + 5;
                    for (iVar5 = 0; iVar5 <= iVar9; iVar5 = iVar5 + 1)
                    {
                        puVar8++;
                        if (*puVar8 != 0)
                        {
                            nMloadId = IspMLoadConvertIDs(iVar5);
                            __src = IspMLoadConvertBuffAddr(nMloadId,&(pIVar11->tIqOutput).tMload);
                            __dest = IspMLoadConvertBuffAddr(nMloadId,&pChData->tIq[uVar4].tIqOutput.tMload);
                            __n = IspMLoadGetSize(nMloadId);
                            if (((__src != NULL) && (__dest != NULL)) && (__n != 0))
                            {
                                memcpy(__dest,__src,__n);
                            }
                        }
                    }
                }
                if ((pChData->bChEnabled == 0) && (uVar4 = IspLogGetEn(), (uVar4 & 0x2) != 0))
                {
                    CamOsPrintf("%s, ch data:%p\n","CameraSwitchToNextIqPerFrameIndex",pChData);
                }
                uVar14 = (u64)((u32)(pChData->ntIqPerFrame_active_index + 1) % (u32)(9)) << 32;
                pChData->ntIqPerFrame_active_index = (u32)(uVar14 >> 0x20);
            }
            uVar3 = 1 << (uVar3 & 0xff);
            if (((uVar3 & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAe) != 0) && (-1 < (int)(pChData->nFlagCus3A << 0x18)))
            {
                CameraIspAlgo_DoAe(isp_drv_handle,pChData,ptStats);
            }
            if ((uVar3 & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAwb) != 0)
            {
                CameraIspAlgo_DoAwb(pChData,ptStats);
            }
            CameraIspAlgo_RefreshIqGainData(pChData);
            if ((uVar3 & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoIq) != 0)
            {
                CameraIspAlgo_DoIq(pChData,ptStats);
                uVar3 = pChData->ntIq_active_index;
                puVar8 = pChData->tIq[uVar3].tIqOutput.tIsp.dirty;
                puVar6 = pChData->tIq[uVar3].tIqOutput.tIsp.dirtyShd;
                do
                {
                    puVar10 = puVar8 + 4;
                    puVar7 = puVar6 + 4;
                    *(u32 *)puVar6 = *(u32 *)puVar8;
                    puVar8 = puVar10;
                    puVar6 = puVar7;
                } while (puVar10 != pChData->tIq[uVar3].tIqOutput.tIsp.dirty + 0x2c);
                *(u16 *)puVar7 = *(u16 *)puVar10;
                *(u32 *)pChData->tIq[uVar3].tIqOutput.tMload.dirtyShd = *(u32 *)pChData->tIq[uVar3].tIqOutput.tMload.dirty;
                *(u16 *)(pChData->tIq[uVar3].tIqOutput.tMload.dirtyShd + 4) = *(u16 *)(pChData->tIq[uVar3].tIqOutput.tMload.dirty + 4);
            }
            CameraIspAlgo_DoIqPerFrame(pChData,ptStats);
            memcpy(pChData->tIqShdPerFrame + pChData->ntIqPerFrame_active_index, &pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.ShdPerFrame,0x400);
            (pChData->tDbgInfo).nAwbR = (u32)(pChData->tAwb).tAwbOutput.tGain.nRgain;
            (pChData->tDbgInfo).nAwbGR = (u32)(pChData->tAwb).tAwbOutput.tGain.nGrgain;
            (pChData->tDbgInfo).nAwbGB = (u32)(pChData->tAwb).tAwbOutput.tGain.nGbgain;
            (pChData->tDbgInfo).nAwbB = (u32)(pChData->tAwb).tAwbOutput.tGain.nBgain;
            uVar14 = (u64)((u32)(u32FrameNum) % (u32)(6)) << 32;
            uVar3 = (u32)(uVar14 >> 0x20);
            uVar2 = DrvIsp_GetVpeCmdqFenceId();
            (pChData->tDbgInfo).nLastFrameIndex = uVar3;
            (pChData->tDbgInfo).VpeCmdQFenceID = (u32)uVar2;
            (pChData->tDbgInfo).Shutter[uVar3] = (pChData->tAe).tAeOutput.Shutter;
            (pChData->tDbgInfo).SensorGain[uVar3] = (pChData->tAe).tAeOutput.SensorGain;
            (pChData->tDbgInfo).ColorTmp[uVar3] = (u32)(pChData->tAwb).tAwbOutput.nColorTmp;
            CameraIsp_SaveFrameMetaDataInfoToPool(pChData);
            return;
        }
        uVar3 = IspLogGetEn();
        if (uVar3 & 0x2)
        {
            CamOsPrintf("%s, NULL handle\n","CameraIspAlgo_UpdateIQ");
            return;
        }
    }
}

void CameraIsp_SensorShutterGainCompensation(unsigned int nVifCh, IspMidChData_t *pChData)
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

void CameraIsp_AddIqShadowWorkQueue(unsigned int nSerialCh, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32IspShadowFrmCntDiff, CameraIqGroup_e eCameraShadowGroup)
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

}

void IspMidWqApplyDGain(void *pParam)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    u32 u32gain_p1;
    u32 u32gain_post;
    u32 u32gain_p0_pre;
    IspMidChData_t *pIVar2;
    u32 local_24;

    handle = DrvIsp_GetHandle();
    if (((handle != (ISP_DRV_HANDLE)0x0) && (pIVar2 = g_tIspMidHandler.pChData[*(int *)pParam], pIVar2 != NULL)) && (pIVar2->bChEnabled != 0))
    {
        local_24 = *(u32 *)((int)pParam + 0x2c);
        u32gain_p1 = *(u32 *)((int)pParam + 0x30);
        u32gain_post = *(u32 *)((int)pParam + 0x34);
        uVar1 = IspMid_IsPost3DNR(pIVar2->eRunningMode,(pIVar2->tIspAttr).eHdrType);
        if (uVar1 == 0)
        {
            u32gain_p0_pre = local_24;
            local_24 = 0;
        }
        else
        {
            u32gain_p0_pre = 0;
        }
        if ((pIVar2->tIspAttr).bIsEnableHdrPipe == 1)
        {
            *(u32 *)((int)pParam + 0xc) = 0x400;
            *(u32 *)((int)pParam + 0x14) = 0x400;
            *(u32 *)((int)pParam + 0x24) = 0x400;
            *(u32 *)((int)pParam + 0x1c) = 0x400;
        }
        DrvIsp_ApplyDGain(handle,(IQ_WBG_CFG *)((int)pParam + 4),u32gain_p0_pre,local_24,u32gain_p1, u32gain_post);
    }
}

static inline void IspMidWqApplyDGainBypassMode(void *pParam)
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
            CamOsPrintf("%s, NULL handle!\n",__FUNCTION__);
        }
    }
    else
    {
        memset(&tWbg,0,sizeof(tWbg));
        DrvIsp_ApplyDGain(handle,&tWbg,0,0,0,0);
    }
}

void IspWqIspApplyAeOutputParam(void *pParam)
{
    u32 uVar1;
    int a2;
    IspMidChData_t *pIVar2;

    if (*(u32 *)pParam < 4)
    {
        pIVar2 = g_tIspMidHandler.pChData[*(u32 *)pParam];
        if ((pIVar2 == NULL) || (pIVar2->bChEnabled == 0))
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                a2 = 0xedc;
                goto LAB_000346ec;
            }
        }
        else
        {
            (pIVar2->tAe).tAeOutput.Shutter = *(u32 *)((int)pParam + 4);
            (pIVar2->tAe).tAeOutput.SensorGain = *(u32 *)((int)pParam + 8);
            (pIVar2->tAe).tAeOutput.IspGain = *(u32 *)((int)pParam + 0xc);
            (pIVar2->tAe).tAeOutput.ShutterHDR = *(u32 *)((int)pParam + 0x10);
            (pIVar2->tAe).tAeOutput.SensorGainHDR = *(u32 *)((int)pParam + 0x14);
            (pIVar2->tAe).tAeOutput.IspGainHDR = *(u32 *)((int)pParam + 0x18);
            (pIVar2->tAe).tAeOutput.CurYx10 = *(u32 *)((int)pParam + 0x1c);
            (pIVar2->tAe).tAeOutput.AvgYx10 = *(u32 *)((int)pParam + 0x20);
            (pIVar2->tAe).tAeOutput.FNx10 = *(u16 *)((int)pParam + 0x24);
            (pIVar2->tAe).tAeOutput.DebandFPS = *(u32 *)((int)pParam + 0x28);
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            a2 = 0xed5;
LAB_000346ec:
            CamOsPrintf("%s, line:%d error!\n","IspWqIspApplyAeOutputParam",a2);
            return;
        }
    }
}

void CameraIsp_AddDGainWorkQueue(unsigned int nSerialCh, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32Dgain_Frm_Cnt_Diff)
{
    IqInfo_t *pIq;
    IspMidWorkParam_t tIspMidWorkParam;
    void *pTempAddr;

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_DBG(KERN_ERR "%s channel %u not exist\n", __FUNCTION__, nSerialCh);
        return;
    }

    if (pChData->IqNE0.dummy2 == 0xDB)
        return;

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

    IspMidWorkAdd(&pChData->tIspMidWorkQ, uFrameID + u32Dgain_Frm_Cnt_Diff, IspMidWqApplyDGain, ISPMID_WORK_PARAM_TYPE_3A, &tIspMidWorkParam, "DGain", IspMid_IsFrameMode(pChData->tIspAttr.eMode));
}

void CameraISP_AddDGainBypassModeWorkQueue(unsigned int nSerialCh, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32Dgain_Frm_Cnt_Diff)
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

inline void IspMidWqSetSensorShutter(void *pParam)
{
    if (-1 < (int)(g_nIspSkipFuncFlag << 0x1f))
    {
        DrvSensorSetUs(*(u32 *)pParam,*(u32 *)((int)pParam + 8));
        return;
    }
}

inline void IspMidWqSetSensorGain(void *pParam)
{
    if (-1 < (int)(g_nIspSkipFuncFlag << 0x1f))
    {
        DrvSensorSetGain(*(u32 *)pParam,*(u32 *)((int)pParam + 4));
        return;
    }
}

void CameraIsp_AddSensorShutterGainWorkQueue(unsigned int nVifCh, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32Shutter_Frm_Cnt_Diff, unsigned int u32Gain_Frm_Cnt_Diff)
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
        return;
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

}

void CameraISP_AddAeOutputParamWorkQueue(unsigned int nChSerialNum, IspMidChData_t *pChData, long long unsigned int uFrameID, unsigned int u32IspAeOutputParamFrameDiff)
{
    IspMidWorkParam_t tIspMidWorkParam;
    AeInfo_t *pAe;

    if (nChSerialNum >= 4)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 3966);
        return;
    }

    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 3972);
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

void CameraIsp_SensorAeNotify(unsigned int nVifCh, IspMidChData_t *pChData, SensorNotifyType_e eNofityFrameType)
{
    u8 uVar1;
    u32 uVar2;

    if ((pChData == NULL) || (pChData->bChEnabled == 0))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
        {
            CamOsPrintf("\0013%s channel %u not exist\n",__FUNCTION__,nVifCh);
            return;
        }
    }
    else if (-1 < (int)(g_nIspSkipFuncFlag << 0x1f))
    {
        uVar1 = IspMid_IsEnableHdrPipe(pChData->eRunningMode);
        if ((uVar1 != 0) && (nVifCh == 0))
        {
            DrvSensorAeNotify(0,eNofityFrameType);
            nVifCh = DrvIsp_Vif_GetHdrChOffset();
        }
        DrvSensorAeNotify(nVifCh,eNofityFrameType);
        return;
    }
}

void CameraIspAlgo_AWB_SwitchSourceHdrPipe(unsigned int nSerialCh, IspMidChData_t *pChData)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    u32 uVar2;
    u32 uVar3;
    ISP_AWB_SOURCE_SELECT eAwbSrcSel;
    u32 uStack_20;
    ISP_AWB_SOURCE_SELECT eIsp_AWB_Source;

    uStack_20 = nSerialCh & 0xffffff;
    eIsp_AWB_Source = (ISP_AWB_SOURCE_SELECT)pChData;
    handle = DrvIsp_GetHandle();
    if ((((pChData != NULL) && (pChData->bChEnabled != 0)) && (handle != (ISP_DRV_HANDLE)0x0)) && (uVar1 = IspMid_IsEnableHdrPipe(pChData->eRunningMode), uVar1 != 0))
    {
        uVar2 = DrvIsp_GetSensorFrameCount();
        uVar3 = pChData->nSensorLastFrame;
        pChData->nSensorLastFrame = uVar2;
        if (uVar3 < uVar2)
        {
            DrvIsp_AWB_GetStatsEnable(handle,(MS_BOOL *)((int)&uStack_20 + 3));
            if (*(u8 *)((char *)&uStack_20 + 3) == 0)
            {
                if (pChData->bNextFrameEnable == 1)
                {
                    DrvIsp_AWB_StatsEnable(handle,1);
                }
                else
                {
                    DrvIsp_AWB_GetSourceSelect(handle,&eIsp_AWB_Source);
                    if (eIsp_AWB_Source == AWB_SOURCE_P0_OBC_BF_HDR)
                    {
                        eAwbSrcSel = AWB_SOURCE_P1_OBC_BF_HDR;
                    }
                    else
                    {
                        eAwbSrcSel = AWB_SOURCE_P0_OBC_BF_HDR;
                    }
                    eIsp_AWB_Source = eAwbSrcSel;
                    DrvIsp_AWB_StatisticConfigHDR(handle,(IspInOutAttr_t *)&pChData->tIspAttr,eAwbSrcSel);
                    DrvIsp_AWB_SwitchHwBuffForHdrPipe(handle,eAwbSrcSel == AWB_SOURCE_P1_OBC_BF_HDR);
                }
                pChData->bNextFrameEnable = pChData->bNextFrameEnable + 1 & 1;
            }
            else
            {
                DrvIsp_AWB_StatsEnable(handle,0);
            }
        }
    }
}

void FrameDoneProc(void *pData, void *pParam)
{
    int (*p_Var1)();
    u32 uVar2;
    ISP_DRV_HANDLE handle;
    int iVar3;
    u32 uVar4;
    void *pvVar5;

    CamOsMutexLock((void *)((int)pData + 4));
    uVar4 = *(u32 *)pData;
    if (uVar4 < 4)
    {
        iVar3 = *(int *)((int)pData + (uVar4 + 0x22) * 4);
        if (iVar3 == 0)
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
            {
                CamOsPrintf("[%s] pChData is NULL: %d\n",__FUNCTION__,uVar4);
            }
        }
        else if ((*(char *)(iVar3 + 0x15b58) != 0) && ((g_nIspSkipFuncFlag & 2) == 0))
        {
            uVar4 = IspLogGetEn();
            if ((int)(uVar4 << 0x1d) < 0)
            {
                IspLogPrintTimeStamp("FE_P+");
            }
            handle = DrvIsp_GetHandle();
            if (handle == (ISP_DRV_HANDLE)0x0)
            {
                uVar4 = IspLogGetEn();
                if ((int)(uVar4 << 0x1e) < 0)
                {
                    CamOsPrintf("%s, NULL handle!\n","FrameDoneProcRealTimeMode");
                }
            }
            else
            {
                if (*(int *)(iVar3 + 0x15d10) != 0)
                {
                    DrvIsp_CopyStatisBufInfo (handle,(IspAllStats_t *)(iVar3 + 0x15d28), (u8)*(u32 *)(iVar3 + 0x15aa4) & 0x80);
                    p_Var1 = g_tIspMidHandler.tMemAlloc.flush_cache;
                    pvVar5 = *(void **)(iVar3 + 0x15d10);
                    uVar4 = DrvIsp_HWBufferAllocSize();
                    (*p_Var1)(pvVar5,uVar4);
                }
                *(int *)(iVar3 + 0x15eb0) = *(int *)(iVar3 + 0x15eb0) + 1;
                uVar4 = IspLogGetEn();
                if ((int)(uVar4 << 0x1d) < 0)
                {
                    IspLogPrintTimeStamp("FE_P-");
                }
            }
        }
    }
    CamOsMutexUnlock((void *)((int)pData + 4));
}

void FrameStartProc(void *pData, void *pParam)
{
    IspMidHandle_t *ptIspMidHandler = (IspMidHandle_t *)pData;
    IspMidChData_t *pChData = NULL;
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

    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);

    if (!IspMid_IsFrameMode(pChData->eRunningMode) && ptIspMidHandler->nCmdQBufMode)
    {
        u16 u16CurFence;

        u16CurFence = DrvIsp_GetDebugFenceID(hIsp, 2);
        if (u16CurFence < gu16CmdIspIdleFenceId)
        {
            ISPMID_INFO("[Skip IQ]F0: (%u , %u)\n", gu16CmdIspIdleFenceId, u16CurFence);
            bSkipFrameEn = 1;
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
        if (pChData->tAe.tAeOutput.Change && (pChData->nCtrlFlag & 0x10) && ((pChData->nFlagCus3A & 0xC0) != 0x80))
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

    if ((pChData->nCtrlFlag & 0x10) && !(pChData->nFlagCus3A & 0x2) && ((pChData->nFlagCus3A & 0xC0) != 0x80))
    {
        IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR, 0);
        CameraIsp_SensorAeNotify(nVifCh, pChData, SENSOR_FRAME_ACTIVE);
        if (!pChData->bChEnabled)
            goto FrameStartProc_End;
    }

    IspMidWorkExecute(&pChData->tIspMidWorkQ, pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_3A, 0);

    DrvIsp_IrqRotProcFramePeriod(hIsp);

    _CameraIsp_ApplyIQ(&g_tIspMidHandler, nSerialCh, eCameraIqGroup0_FE, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);

    if (!IspMid_IsFrameMode(pChData->eRunningMode) && ptIspMidHandler->nCmdQBufMode)
    {
        CameraIsp_MaskIspInput(pChData->eRunningMode, CameraIsp_VifCh2IspPipe(nVifCh, pChData), 0);
        CameraIspCmdqBuffer_FinishBufferWrite(pChData);
    }

    if ((pChData->nCtrlFlag & 0x70) && (pChData->nFlagCus3A & 0x1A))
        IspmidFrameEvent(g_tIspMidHandler.nCurSerialCh, 0);

FrameStartProc_End:
    pChData->nFlagCus3A &= ~0x40;
    CamOsMutexUnlock(&ptIspMidHandler->tGlobalLock);

    if (IspLogGetEn() & 0x4)
        IspLogPrintTimeStamp("FS_P-");
}

void EarlyAeDoneProc(void *pData, void *pParam)
{
    int (*p_Var1)();
    u8 uVar2;
    u32 uVar3;
    ISP_DRV_HANDLE handle;
    u32 uVar4;
    void *pvVar5;
    u32 uVar6;
    IspMidChData_t *pChData;
    u32 uVar7;
    u64 uVar8;
    CamOsTimespec_t tCurTempTime;

    CamOsMutexLock((void *)((int)pData + 4));
    uVar7 = *(u32 *)pData;
    if (uVar7 < 4)
    {
        pChData = *(IspMidChData_t **)((int)pData + (uVar7 + 0x22) * 4);
        if (pChData == NULL)
        {
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1e) < 0)
            {
                CamOsPrintf("[%s] pChData is NULL: %d\n",__FUNCTION__,uVar7);
            }
        }
        else if ((pChData->bChEnabled != 0) && (-1 < (int)(g_nIspSkipFuncFlag << 0x1e)))
        {
            CamOsGetMonotonicTime(&tCurTempTime);
            g_nTempStartEarlyAeDoneNanoSec = tCurTempTime.nNanoSec;
            uVar2 = IspMid_IsFrameMode(pChData->eRunningMode);
            if (uVar2 == 0)
            {
                handle = DrvIsp_GetHandle();
                if (handle == (ISP_DRV_HANDLE)0x0)
                {
                    uVar7 = IspLogGetEn();
                    if ((int)(uVar7 << 0x1e) < 0)
                    {
                        CamOsPrintf("%s, NULL handle!\n",__FUNCTION__);
                    }
                }
                else
                {
                    uVar7 = CameraIsp_GetVifChBySensorId(pChData->nSensorID);
                    if (((int)(pChData->nFlagCus3A << 0x18) < 0) && ((pChData->tHwStatisticsBufPoolInfo).nVirt != 0))
                    {
                        DrvIsp_CopyAeStatisBufInfo(handle,&pChData->tRefStatisticsBuf);
                        p_Var1 = g_tIspMidHandler.tMemAlloc.flush_cache;
                        pvVar5 = (void *)(pChData->tHwStatisticsBufPoolInfo).nVirt;
                        uVar3 = DrvIsp_HWBufferAllocSize();
                        (*p_Var1)(pvVar5,uVar3);
                        uVar8 = (u64)((u32)((u32)pChData->nFrameCount) % (u32)(100)) << 32;
                        if ((int)(uVar8 >> 0x20) == 0)
                        {
                            CamOsPrintf("\n-EarlyAeDone.");
                        }
                        if (-1 < (int)(pChData->nFlagCus3A << 0x1e))
                        {
                            uVar8 = (u64)((u32)((u32)pChData->nFrameCount) % (u32)((pChData->tIsp_3A_FrameCnt).nISP3AFramePeriodTotal)) << 32;
                            uVar3 = 1 << ((u32)(uVar8 >> 0x20) & 0xff);
                            if ((uVar3 & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAe) != 0)
                            {
                                CameraIspAlgo_DoAe(handle,pChData,&pChData->tRefStatisticsBuf);
                            }
                            uVar6 = pChData->nSensorLastFrame;
                            uVar4 = DrvIsp_GetSensorFrameCount();
                            if (uVar6 == uVar4)
                            {
                                uVar4 = DrvIsp_GetDbgInputLineCnt(handle);
                                uVar6 = ((int)(((pChData->tIspAttr).nIspEarlyAeDoneRatio + 5) * (u32)(pChData->tIspAttr).u16InHeight) / (int)(100));
                                if (uVar4 < uVar6)
                                {
                                    if ((((uVar3 & (pChData->tIsp_3A_FrameCnt).nISP3AFrameCountDoAe) != 0) && ((int)(pChData->nCtrlFlag << 0x1b) < 0)) && ((pChData->tAe).tAeOutput.Change != 0))
                                    {
                                        CameraIsp_AddSensorShutterGainWorkQueue (uVar7,pChData,pChData->nFrameCount, (pChData->tIsp_3A_FrameCnt).uShutterFrmCntDiff, (pChData->tIsp_3A_FrameCnt).uGainFrmCntDiff);
                                    }
                                    if ((int)(pChData->nCtrlFlag << 0x1b) < 0)
                                    {
                                        IspMidWorkExecute(&pChData->tIspMidWorkQ,pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR,0);
                                        CameraIsp_SensorAeNotify(uVar7,pChData,SENSOR_FRAME_ACTIVE);
                                    }
                                    goto LAB_0003b304;
                                }
                            }
                            uVar7 = DrvIsp_GetDbgInputLineCnt(handle);
                            CamOsPrintf("\n[ae_done] line = %d",uVar7);
                            pChData->nFlagCus3A = pChData->nFlagCus3A | 0x40;
                        }
                    }
                }
            }
        }
    }
LAB_0003b304:
    CamOsMutexUnlock((void *)((int)pData + 4));
}

int CameraContextSwitch(unsigned int nSerialCh, long long unsigned int nMetaInfo)
{
    u32 uVar1;
    IspMidChData_t *pIVar2;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    pIVar2 = g_tIspMidHandler.pChData[nSerialCh];
    if ((pIVar2 != NULL) && (pIVar2->bChEnabled != 0))
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return 0;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1e) < 0)
    {
        CamOsPrintf("%s, ch:%u data:%p\n",__FUNCTION__,nSerialCh,pIVar2);
    }
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    return -1;
}

static int CameraMemAlloc(unsigned char *pu8Name, unsigned int nSize, long long unsigned int *pPtr)
{
    u32 uVar1;
    void *_pVirtPtr;
    void *_pPhysPtr;
    void *_pMiuPtr;

    uVar1 = CamOsDirectMemAlloc(pu8Name,nSize,&_pVirtPtr,&_pPhysPtr,&_pMiuPtr);
    *(void **)pPtr = _pMiuPtr;
    *(u32 *)((int)pPtr + 4) = 0;
    return -(u32)(uVar1 != 0);
}

static int CameraMemFree(long long unsigned int u64MiuAddr)
{
    void *pvVar1;
    u32 uVar2;

    pvVar1 = CamOsDirectMemMiuToPhys((void *)u64MiuAddr);
    pvVar1 = CamOsDirectMemPhysToVirt(pvVar1);
    uVar2 = CamOsDirectMemRelease(pvVar1,0);
    return -(u32)(uVar2 != 0);
}

static void *CameraMemMap(long long unsigned int u64MiuAddr, unsigned int u32Size, unsigned char bCache)
{
    void *pvVar1;

    pvVar1 = CamOsDirectMemMiuToPhys((void *)u64MiuAddr);
    pvVar1 = CamOsDirectMemPhysToVirt(pvVar1);
    return pvVar1;
}

static void CameraMemUnmap(void *pVirtAddr)
{

}

static int CameraFlushCache(void *pVirtAddr, unsigned int u32Size)
{
    CamOsMemInvalidate(pVirtAddr,u32Size);
    return 0;
}

int CameraAllocDmaBuffer(void *ptMemAlloc, char *pName, unsigned int nReqSize, unsigned int *pPhysAddr, unsigned int *pVirtAddr, unsigned int *pMiuAddr, unsigned char bCache)
{
    u32 uVar1;
    u32 uVar2;
    void *pvVar3;
    int iVar4;
    u64 u64Addr = 0;

    uVar1 = (*g_tIspMidHandler.tMemAlloc.alloc)((u8 *)pName,nReqSize,&u64Addr);
    if (uVar1 == 0)
    {
        pvVar3 = (*g_tIspMidHandler.tMemAlloc.map)(u64Addr,nReqSize,bCache);
        *pVirtAddr = (u32)pvVar3;
        *pMiuAddr = (u32)u64Addr;
        pvVar3 = (void *)(u32)u64Addr;
        if (ptMemAlloc == NULL)
        {
            pvVar3 = CamOsDirectMemMiuToPhys((void *)(u32)u64Addr);
        }
        *pPhysAddr = (u32)pvVar3;
        uVar1 = IspLogGetEn();
        iVar4 = 0;
        if ((uVar1 & 8) != 0)
        {
            CamOsPrintf("[%s]Sz=0x%x , Vir=0x%x, Miu=0x%x, C=%d ==\n",pName,nReqSize,*pVirtAddr,*pMiuAddr, (u32)bCache);
            iVar4 = 0;
        }
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("[ISP] Failed to allocate physical memory, req size = 0x%X, err code = 0x%X\n", nReqSize,uVar1);
        }
        iVar4 = -1;
    }
    return iVar4;
}

int CameraFreeDmaBuffer(unsigned int nMiuAddr, unsigned int nVirt, unsigned int nBufSize)
{
    (*g_tIspMidHandler.tMemAlloc.flush_cache)((void *)nVirt,nBufSize);
    (*g_tIspMidHandler.tMemAlloc.unmap)((void *)nVirt);
    (*g_tIspMidHandler.tMemAlloc.free)((u64)nMiuAddr);
    return 0;
}

int CameraIsp_WorkQueueInit(IspMidChData_t *pChData, unsigned int u32OpenCnt)
{
    if (!pChData)
        return -1;

    if (IspMidWorkCreate(&pChData->tIspMidWorkQ) == ISPMID_WORK_FAIL)
        return -1;

    return 0;
}

int CameraIsp_WorkQueueFlush(IspMidChData_t *pChData, unsigned int u32OpenCnt)
{
    if (pChData != NULL)
    {
        IspMidWorkFlush(&pChData->tIspMidWorkQ);
        if (u32OpenCnt == 0)
        {
            IspDriverThreadWqFlush();
        }
        return 0;
    }
    return -1;
}

int CameraIsp_WorkQueueDeInit(IspMidChData_t *pChData, unsigned int u32OpenCnt)
{
    if (!pChData)
        return -1;

    IspMidWorkDestroy(&pChData->tIspMidWorkQ);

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
        return 0;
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
            ptIspAttr->eSnrBayerID = BAYER_RG;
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
        ptIspAttr->eYuvOrder = YUV422_CY;
        break;
    }

    ptIspAttr->eMode = (IspInOutMode_e)pOpenAttr->eMode;

    ptIspAttr->eHdrType = (IspHDRType_e)pOpenAttr->eHdrType;

    switch (pOpenAttr->ePixelFmt)
    {
    case eCameraPixelFormat_Bayer8BPP:
        ptIspAttr->eIspDataPrecision = ISP_DATAPRECISION_8;
        break;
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

    memset(&ptIspAttr->tAeWin, 0, sizeof(ptIspAttr->tAeWin));
    ptIspAttr->tAeWin.u2BlkNum_x = 32;
    ptIspAttr->tAeWin.u2BlkNum_y = 32;

    memset(&ptIspAttr->tAwbWin, 0, sizeof(ptIspAttr->tAwbWin));
    ptIspAttr->tAwbWin.u2BlkNum_x = 128;
    ptIspAttr->tAwbWin.u2BlkNum_y = 90;

    if (pChData->nFlagCus3A & 0x80)
        ptIspAttr->nIspEarlyAeDoneRatio = 85;
    else
        ptIspAttr->nIspEarlyAeDoneRatio = 100;

    memcpy(&pChData->tIspAttr, ptIspAttr, sizeof(IspInOutAttr_t));

    return 0;
}

int CameraIsp_HdrPipeAllocateBuffer(unsigned int nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    u8 uVar1;
    u32 uVar2;
    int iVar3;
    CameraMode_e eMode;
    u32 uVar4;
    u32 local_24;
    u32 local_20;
    u32 local_1c[2];

    local_24 = 0;
    local_20 = 0;
    local_1c[0] = 0;
    if (((pOpenAttr == NULL) || (pChData == NULL)) || (ptIspAttr == NULL))
    {
LAB_00037590:
        iVar3 = -1;
    }
    else
    {
        if (nPipe == 0)
        {
            eMode = pOpenAttr->eMode;
            uVar1 = IspMid_IsFrameMode(eMode);
            if ((uVar1 == 0) && (uVar1 = IspMid_IsEnableHdrPipe(eMode), uVar1 != 0))
            {
                switch(ptIspAttr->eIspDataPrecision)
                {
                    case ISP_DATAPRECISION_8:
                    case ISP_DATAPRECISION_10:
                    case ISP_DATAPRECISION_12:
                    uVar4 = (ptIspAttr->tCrop).h;
                    uVar2 = (ptIspAttr->tCrop).w + 0xf >> 4;
                    break;
                    case ISP_DATAPRECISION_16:
                    uVar4 = (ptIspAttr->tCrop).h;
                    uVar2 = (ptIspAttr->tCrop).w + 7 >> 3;
                    break;
                    default:
                    uVar2 = IspLogGetEn();
                    if ((int)(uVar2 << 0x1e) < 0)
                    {
                        CamOsPrintf("[%s] data precision error!! fmt: %d\n",__FUNCTION__, ptIspAttr->eIspDataPrecision);
                    }
                    goto LAB_00037590;
                }
                uVar2 = uVar2 * uVar4 * 0x10;
                uVar4 = (int)uVar2 >> 3;
                g_tIspMidHandler.tP1Buf.nPitch = ((u32)(uVar2) / (u32)((ptIspAttr->tCrop).h));
                g_tIspMidHandler.tP1Buf.nWidth = (ptIspAttr->tCrop).w;
                g_tIspMidHandler.tP1Buf.nHeight = (ptIspAttr->tCrop).h;
                uVar2 = pOpenAttr->nHdrBufAddrByMI;
                if (uVar2 == 0)
                {
                    iVar3 = CameraAllocDmaBuffer (pOpenAttr->ptMemAlloc,"HDR_BUF",uVar4,&local_24,&local_20,local_1c,0 );
                    if (iVar3 != 0)
                    {
                        __memzero(&g_tIspMidHandler.tP1Buf,0x1c);
                        uVar2 = IspLogGetEn();
                        if ((int)(uVar2 << 0x1e) < 0)
                        {
                            CamOsPrintf("[%s] Fail to allocate HDR buffer!!!!!\n", __FUNCTION__);
                        }
                        goto LAB_00037590;
                    }
                    g_tIspMidHandler.tP1Buf.nVirt = local_20;
                    g_tIspMidHandler.tP1Buf.nPhysAddr = local_24;
                    g_tIspMidHandler.tP1Buf.nMiuAddr = local_1c[0];
                    g_tIspMidHandler.tP1Buf.nBufSize = uVar4;
                }
                else
                {
                    g_tIspMidHandler.tP1Buf.nVirt = 0;
                    g_tIspMidHandler.tP1Buf.nPhysAddr = uVar2;
                    g_tIspMidHandler.tP1Buf.nMiuAddr = uVar2;
                }
                uVar2 = IspLogGetEn();
                if ((int)(uVar2 << 0x1c) < 0)
                {
                    CamOsPrintf("[%s] BufSize = 0x%x, Addr = 0x%x\n",__FUNCTION__,uVar4, g_tIspMidHandler.tP1Buf.nMiuAddr);
                }
            }
        }
        iVar3 = 0;
    }
    return iVar3;
}

int CameraIsp_HdrPipeReleaseBuffer(unsigned int nPipe, IspMidChData_t *pChData)
{
    u8 uVar1;
    CameraMode_e eMode;

    if (nPipe == 0)
    {
        eMode = pChData->eRunningMode;
        uVar1 = IspMid_IsFrameMode(eMode);
        if ((uVar1 == 0) && (uVar1 = IspMid_IsEnableHdrPipe(eMode), uVar1 != 0))
        {
            if ((g_tIspMidHandler.tP1Buf.nMiuAddr != 0) && (g_tIspMidHandler.tP1Buf.nVirt != 0))
            {
                CameraFreeDmaBuffer(g_tIspMidHandler.tP1Buf.nMiuAddr,g_tIspMidHandler.tP1Buf.nVirt, g_tIspMidHandler.tP1Buf.nBufSize);
            }
            __memzero(&g_tIspMidHandler.tP1Buf,0x1c);
        }
    }
    return 0;
}

int CameraIsp_HdrPipeInit(unsigned int nPipe, CameraOpenAttr_t *pOpenAttr, IspMidChData_t *pChData, IspInOutAttr_t *ptIspAttr)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    u32 uVar2;
    char *pcVar3;
    CameraMode_e eMode;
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
    eMode = pOpenAttr->eMode;
    uVar1 = IspMid_IsFrameMode(eMode);
    if (uVar1 != 0)
    {
        return 0;
    }
    uVar1 = IspMid_IsEnableHdrPipe(eMode);
    if (uVar1 == 0)
    {
        DrvIsp_RawStorePipeDisable(handle,0);
        DrvIsp_RawFetchPipeDisable(handle,0);
        return 0;
    }
    if ((g_tIspMidHandler.tP1Buf.nWidth < (ptIspAttr->tCrop).w) || (g_tIspMidHandler.tP1Buf.nHeight < (ptIspAttr->tCrop).h))
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1f))
        {
            return -1;
        }
        CamOsPrintf("%s,line:%d error!",__FUNCTION__,0x17f7);
        return -1;
    }
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1c) < 0)
    {
        CamOsPrintf("HDR_P1 (w,h) = (%d, %d), Depth = %d\n",g_tIspMidHandler.tP1Buf.nWidth, g_tIspMidHandler.tP1Buf.nHeight,ptIspAttr->eIspDataPrecision);
    }
    DrvIsp_DMA_WdmaFifoConfig(handle,1);
    __memzero(&tRawStoreCfg,0x48);
    switch(ptIspAttr->eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer8BPP;
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1c)) break;
        pcVar3 = "HDR 8-bits\n";
        goto override_prt_37782_1caeecd2;
        case ISP_DATAPRECISION_10:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1c) < 0)
        {
            pcVar3 = "HDR 10-bits\n";
            goto override_prt_37782_1caeecd2;
        }
        break;
        case ISP_DATAPRECISION_12:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1c) < 0)
        {
            pcVar3 = "HDR 12-bits\n";
            goto override_prt_37782_1caeecd2;
        }
        break;
        default:
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] data precision error!! fmt: %d\n",__FUNCTION__, ptIspAttr->eIspDataPrecision);
        }
        case ISP_DATAPRECISION_16:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1c) < 0)
        {
            pcVar3 = "HDR 16-bits\n";
            override_prt_37782_1caeecd2: CamOsPrintf(pcVar3);
        }
        break;
        case ISP_DATAPRECISION_FBC_12:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_BayerFbc12;
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1c) < 0)
        {
            pcVar3 = "HDR FBC12\n";
            goto override_prt_37782_1caeecd2;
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
    __memzero(&tRawStoreCfg,0x2c);
    switch(ptIspAttr->eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer8BPP;
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1c)) goto LAB_0003782c;
        pcVar3 = "HDR 8-bits\n";
        break;
        case ISP_DATAPRECISION_10:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer10BPP;
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1c)) goto LAB_0003782c;
        pcVar3 = "HDR 10-bits\n";
        break;
        case ISP_DATAPRECISION_16:
        goto LAB_0003780a;
        case ISP_DATAPRECISION_12:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer12BPP;
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1c)) goto LAB_0003782c;
        pcVar3 = "HDR 12-bits\n";
        break;
        default:
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] data precision error!! fmt: %d\n",__FUNCTION__, ptIspAttr->eIspDataPrecision);
        }
LAB_0003780a:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1c)) goto LAB_0003782c;
        pcVar3 = "HDR 16-bits\n";
        break;
        case ISP_DATAPRECISION_FBC_12:
        tRawStoreCfg.ePixelFmt = eCameraPixelFormat_BayerFbc12;
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1c)) goto LAB_0003782c;
        pcVar3 = "HDR FBC12\n";
    }
    CamOsPrintf(pcVar3);
LAB_0003782c:
    tRawStoreCfg.eBayerID = ptIspAttr->eSnrBayerID;
    tRawStoreCfg.nIsRawStoreAutoMode = 1;
    tRawStoreCfg.nHeight = 0;
    tRawStoreCfg.nIsRawStoreRingMode = 1;
    tRawStoreCfg.nPitch[1] = g_tIspMidHandler.tP1Buf.nWidth;
    tRawStoreCfg.nWidth = g_tIspMidHandler.tP1Buf.nHeight;
    tRawStoreCfg.nPitch[0] = g_tIspMidHandler.tP1Buf.nPitch;
    tRawStoreCfg.nPhysAddr[1] = g_tIspMidHandler.tP1Buf.nMiuAddr;
    tRawStoreCfg.eIspDataPrecision = ptIspAttr->eHdrType;
    CameraIsp_RawFetchConfig(eRawFetchNode_P1HEAD,(CameraRawFetchCfg_t *)&tRawStoreCfg);
    return 0;
}

int CameraIsp_HdrPipeDeInit(unsigned int nPipe, IspMidChData_t *pChData)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    CameraMode_e eMode;

    handle = DrvIsp_GetHandle();
    if ((pChData != NULL) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        eMode = pChData->eRunningMode;
        uVar1 = IspMid_IsFrameMode(eMode);
        if (((uVar1 == 0) && (nPipe == 0)) && (uVar1 = IspMid_IsEnableHdrPipe(eMode), uVar1 != 0))
        {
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
        return 0;
    }
    return -1;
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

int CameraRawFetch(unsigned int nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg)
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

int CameraRawFetchTrigger(unsigned int nSerialCh, CameraRawFetchNode_e eNode)
{
    int ret = 0;
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    if (!hIsp)
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return -1;
    }
    if (eNode == eRawFetchNode_P0HEAD || eNode == eRawFetchNode_P1HEAD)
    {
        if (g_tIspMidHandler.nCmdQBufMode && g_tIspMidHandler.pCurMhalCmdQ)
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
            DrvIsp_RawFetchPipeTrigger(hIsp, eNode);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
        else
        {
            if (g_tIspMidHandler.nCmdQBufMode || !g_tIspMidHandler.pCurMhalCmdQ)
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
            DrvIsp_RawFetchPipeTrigger(hIsp, eNode);
        }
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return ret;
    }
    return -1;
}

static int CameraIsp_RawStoreConfig(CameraRawStoreNode_e eRawStoreNode, CameraRawStoreCfg_t *ptRawStoreCfg)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    int iVar2;
    MS_BOOL bEn;
    u32 uVar3;
    u32 nChannel;
    IspWdmaCfg_t tIspRawStoreCfg;

    handle = DrvIsp_GetHandle();
    memset(&tIspRawStoreCfg,0,0x18);
    if ((handle == (ISP_DRV_HANDLE)0x0) || (ptRawStoreCfg == NULL))
    {
LAB_00034a7e:
        iVar2 = -1;
    }
    else
    {
        switch(eRawStoreNode)
        {
            case eRawStoreNode_P0HEAD:
            tIspRawStoreCfg.nIsHeadTail = 1;
            case eRawStoreNode_P0TAIL:
            nChannel = 0;
            break;
            case eRawStoreNode_P1HEAD:
            nChannel = 1;
            tIspRawStoreCfg.nIsHeadTail = 1;
            break;
            case eRawStoreNode_P1TAIL:
            nChannel = 1;
            break;
            default:
            goto LAB_00034a7e;
        }
        switch(ptRawStoreCfg->ePixelFmt)
        {
            case eCameraPixelFormat_Bayer8BPP:
            uVar3 = 0;
            break;
            case eCameraPixelFormat_Bayer10BPP:
            uVar3 = 1;
            break;
            case eCameraPixelFormat_Bayer12BPP:
            uVar3 = 3;
            break;
            default:
            uVar3 = 2;
            break;
            case eCameraPixelFormat_BayerFbc12:
            uVar3 = 10;
        }
        ptRawStoreCfg->eIspDataPrecision = uVar3;
        if (((ptRawStoreCfg->nIsRawStoreRingMode != 0) && (ptRawStoreCfg->nIsRawStoreAutoMode != 0)) && ((ptRawStoreCfg->eIspDataPrecision & 0xfffffffd) == 1))
        {
            ptRawStoreCfg->eIspDataPrecision = 10;
        }
        if (ptRawStoreCfg->eIspDataPrecision == 10)
        {
            DrvIsp_DMA_FbcEnable(handle,nChannel,1);
            DrvIsp_DMA_CompressEnable(handle,1);
        }
        else
        {
            DrvIsp_DMA_FbcEnable(handle,nChannel,0);
        }
        DrvIsp_WDMA_GetMiuReqParam ((u16)eRawStoreNode,(u16)ptRawStoreCfg->nIsRawStoreRingMode, (u16)ptRawStoreCfg->nIsRawStoreAutoMode,&tIspRawStoreCfg.u8MiuReqThrd, &tIspRawStoreCfg.u8MiuReqMax);
        if (((ptRawStoreCfg->nPitch[0] != 0) && (ptRawStoreCfg->nWidth != 0)) && (ptRawStoreCfg->nHeight != 0))
        {
            tIspRawStoreCfg.eIspDataPrecision = ptRawStoreCfg->eIspDataPrecision;
            tIspRawStoreCfg.nIsRawStoreAutoMode = ptRawStoreCfg->nIsRawStoreAutoMode;
            tIspRawStoreCfg.u32Width = ptRawStoreCfg->nWidth;
            tIspRawStoreCfg.u32Height = ptRawStoreCfg->nHeight;
            DrvIsp_RawStorePipeConfig(handle,nChannel,&tIspRawStoreCfg);
        }
        uVar3 = ptRawStoreCfg->nPhysAddr[0];
        if (uVar3 == 0)
        {
            iVar2 = 0;
        }
        else
        {
            uVar1 = GetMiuSelBoundry();
            uVar3 = uVar3 + 0xf & 0x7ffffff0;
            DrvIsp_WdmaMiuSel(handle,nChannel,(u16)(uVar1 <= uVar3));
            if (ptRawStoreCfg->nIsRawStoreRingMode == 0)
            {
                DrvIsp_WdmaSetFrameIndexMode(handle,nChannel,0);
                DrvIsp_RawStorePipeUpdateAddr(handle,nChannel,uVar3);
                bEn = 0;
            }
            else
            {
                DrvIsp_WdmaSetFrameIndexMode(handle,nChannel,1);
                DrvIsp_WdmaUpdateBaseAddrEx(handle,nChannel,uVar3,0);
                DrvIsp_WdmaUpdateBaseAddrEx(handle,nChannel,uVar3,1);
                uVar3 = g_tIspMidHandler.tP1Buf.nHeight;
                if (ptRawStoreCfg->nHeight != 0)
                {
                    uVar3 = g_tIspMidHandler.tP1Buf.nHeight >> 3;
                }
                DrvIsp_DMA_RingBufferSetSize(handle,nChannel,uVar3 - 1);
                bEn = 1;
            }
            DrvIsp_DMA_RingBufferEnable(handle,nChannel,bEn);
            iVar2 = 0;
        }
    }
    return iVar2;
}

inline void CameraISP_ImageStoreLineCntHitProc(void *pData, void *pParam)
{
    u32 uVar1;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    if ((pData == NULL) || (*(char *)((int)pData + 0x15b58) == 0))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x1a66);
        }
    }
    else
    {
        *(int *)((int)pData + 0x15ea4) = *(int *)((int)pData + 0x15ea4) + 1;
    }
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

int CameraRawStore(unsigned int nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg)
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

        if (ptRawStoreCfg->u16DmaEn && (eNode == eRawStoreNode_ISPOUT))
            DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT, CameraISP_ImageStoreLineCntHitProc, pChData);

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

int CameraIspAlgo_LoadIQFile(unsigned int nCh, void **hnd)
{
    u32 uVar1;
    int *pBuf;
    int iVar2;
    int iVar3;
    u32 uVar4;

    if (hnd == NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x1b33);
        }
    }
    else
    {
        Cfg_InitDbgBuf(hnd);
        uVar1 = Cfg_GetDbgBufSize(*hnd);
        uVar4 = uVar1 + 0x1f;
        if ((int)uVar4 < 0)
        {
            uVar4 = uVar1 + 0x2e;
        }
        pBuf = CamOsMemCalloc(1,uVar4 & 0xfffffff0);
        if (pBuf == NULL)
        {
            iVar3 = 0;
            iVar2 = 0;
        }
        else
        {
            iVar2 = CameraReadIqData(nCh,pBuf,uVar1);
            if (iVar2 < 1)
            {
                iVar2 = IspAlgoReadIqBinH(pBuf,uVar1);
                uVar4 = IspLogGetEn();
                if ((int)(uVar4 << 0x1f) < 0)
                {
                    CamOsPrintf("Load default iq size = %d, GetDbgBufSize = %d\n",iVar2,uVar1);
                }
            }
            iVar3 = cfg_InitBinInfo(*hnd,pBuf);
            if ((0 < iVar2) && (iVar3 == *pBuf))
            {
                CamOsMemRelease(pBuf);
                return 0;
            }
        }
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, error!nRetFileSize = %d, checksum = 0x%x, *pIqBuf = 0x%x\n", __FUNCTION__,iVar2,iVar3,*pBuf);
        }
        if (pBuf != NULL)
        {
            CamOsMemRelease(pBuf);
        }
    }
    return -1;
}

void CameraIspAlgo_UnloadIQFile(unsigned int nSensorId, void **hnd)
{
    if (!hnd)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 7284);
        return;
    }

    cfg_ReleaseDBGInfo((ISP_DBGBUF_HANDLE **)hnd);
}

int CameraCapture3AStatistic(unsigned int u32BufType, unsigned int u32VirAddr)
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
            ret = CamOsCopyToUpperLayer((void *)u32VirAddr, pAvgs, nCopySize) ? -1 : 0;
    }
    else if (u32BufType == 1)
    {
        pAvgs = pChData->tRefStatisticsBuf.pAWB;
        nCopySize = 0x8700;
        if (pAvgs && u32VirAddr)
            ret = CamOsCopyToUpperLayer((void *)u32VirAddr, pAvgs, nCopySize) ? -1 : 0;
    }
    else
    {
        ISPMID_DBG("CameraCapture3AStatistic: Invalid type!!!!\n");
    }

    ISPMID_DBG("CameraCapture3AStatistic: type=%d , BufAddr=0x%X, nCopySize = %d\n", u32BufType, u32VirAddr, nCopySize);

    return ret;
}

int CameraGetAeStats(int nCh, int nAeWinSel, unsigned int nBufSize, MS_AE_AVGS *pAvgs, unsigned int *pBlkX, unsigned int *pBlkY)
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

int CameraGetAwbStats(int nCh, int nAwbSrcSel, unsigned int nBufSize, MS_AWB_AVGS *pAvgs, unsigned int *pBlkX, unsigned int *pBlkY)
{
    unsigned int nCopySize = 0;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];

    if ((nCh >= 4) || !pChData || !pAvgs || !pBlkX || !pBlkY)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

    nCopySize = pChData->tIspAttr.tAwbWin.u2BlkNum_x * pChData->tIspAttr.tAwbWin.u2BlkNum_y * sizeof(MS_AWB_AVGS);
    *pBlkX = pChData->tIspAttr.tAwbWin.u2BlkNum_x;
    *pBlkY = pChData->tIspAttr.tAwbWin.u2BlkNum_y;

    if (pChData->bChEnabled)
    {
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

    else
    {
        nCopySize = 0;
    }
    return nCopySize;
}

int CameraGetHistoStats(int nCh, int nHistoSel, unsigned int nBufSize, short unsigned int *pHisto)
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
        memcpy(pHisto, pChData->tRefStatisticsBuf.pHisto1, nCopySize);
        break;
    default:
        return 0;
    }

    return nCopySize;
}

int CameraGetAfStats(int nCh, unsigned int nBufSize, MS_CAM_AF_STATS_ONE_ROW *pAvgs, unsigned int row_num)
{
    u32 uVar1;
    void *pvVar2;
    IspMidChData_t *pIVar3;

    pIVar3 = g_tIspMidHandler.pChData[nCh];
    if (((3 < nCh) || (pIVar3 == NULL)) || (pAvgs == NULL))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch:%u data:NULL\n",__FUNCTION__,nCh);
        }
        return -1;
    }
    if (pIVar3->bChEnabled == 0)
    {
        return 0;
    }
    if (row_num < 0x10)
    {
        pvVar2 = (pIVar3->tRefStatisticsBuf).pAF;
        if (pvVar2 == NULL)
        {
            nBufSize = 0;
        }
        else
        {
            if (0x1af < nBufSize)
            {
                nBufSize = 0x1b0;
            }
            memcpy(pAvgs,(void *)(row_num * nBufSize + (int)pvVar2),nBufSize);
        }
        return nBufSize;
    }
    return 0;
}

int CameraGetRgbIrHistoStats(int nCh, unsigned int nBufSize, short unsigned int *pHisto)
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
    ISP_DRV_HANDLE handle;
    int iVar1;
    IspMidChData_t *pIVar2;

    pIVar2 = g_tIspMidHandler.pChData[nCh];
    handle = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pROI_data != NULL)) && (pIVar2 != NULL)) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        iVar1 = DrvIsp_SetAfROIMode(handle,pROI_data->mode,pROI_data->u32_vertical_block_number);
        return iVar1;
    }
    return 0;
}

int CameraGetAF_ROI_Mode(int nCh, MS_CAM_AF_ROI_MODE *pROI_data)
{
    ISP_DRV_HANDLE handle;
    int iVar1;
    IspMidChData_t *pIVar2;
    ISP_AF_ROI_MODE local_18;
    MS_CAM_AF_ROI_MODE *local_14;

    pIVar2 = g_tIspMidHandler.pChData[nCh];
    local_18 = nCh;
    local_14 = pROI_data;
    handle = DrvIsp_GetHandle();
    if (nCh < 4)
    {
        if (pROI_data == NULL)
        {
            iVar1 = 0;
        }
        else if (pIVar2 == NULL)
        {
            iVar1 = 0;
        }
        else
        {
            iVar1 = 0;
            if (handle != (ISP_DRV_HANDLE)0x0)
            {
                iVar1 = DrvIsp_GetAfROIMode(handle,&local_18,(u32 *)&local_14);
                pROI_data->mode = local_18;
                pROI_data->u32_vertical_block_number = (u32)local_14;
            }
        }
    }
    else
    {
        iVar1 = 0;
    }
    return iVar1;
}

int CameraSetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, unsigned char Win_id)
{
    ISP_DRV_HANDLE handle;
    int iVar1;
    MS_CAM_AF_WIN *pMVar2;
    IspAfSubWin_t *pIVar4;
    IspMidChData_t *pIVar5;
    u32 uVar6;
    u32 uVar7;
    ISP_AF_WIN af_win;
    u32 *puVar3;

    pIVar5 = g_tIspMidHandler.pChData[nCh];
    handle = DrvIsp_GetHandle();
    if (nCh < 4)
    {
        if (pAFWin == NULL)
        {
            iVar1 = 0;
        }
        else if (pIVar5 == NULL)
        {
            iVar1 = 0;
        }
        else
        {
            iVar1 = 0;
            if (handle != (ISP_DRV_HANDLE)0x0)
            {
                pMVar2 = pAFWin;
                pIVar4 = (pIVar5->tIspAttr).tAfWin.AfSubWin + Win_id;
                do
                {
                    puVar3 = &pMVar2->start_y;
                    pIVar4->x_start = pMVar2->start_x;
                    pMVar2 = (MS_CAM_AF_WIN *)puVar3;
                    pIVar4 = (IspAfSubWin_t *)&pIVar4->y_start;
                } while ((MS_CAM_AF_WIN *)puVar3 != pAFWin + 1);
                uVar7 = (pIVar5->tIspAttr).tAfWin.u32InWidth;
                uVar6 = (pIVar5->tIspAttr).tAfWin.u32InHeight;
                af_win.x_start = uVar7 * pAFWin->start_x >> 10;
                af_win.y_start = uVar6 * pAFWin->start_y >> 10;
                af_win.x_end = uVar7 * pAFWin->end_x >> 10;
                af_win.y_end = uVar6 * pAFWin->end_y >> 10;
                iVar1 = DrvIsp_SetAfWin(handle,&af_win,(u32)Win_id);
            }
        }
    }
    else
    {
        iVar1 = 0;
    }
    return iVar1;
}

int CameraGetAFWindow(int nCh, MS_CAM_AF_WIN *pAFWin, unsigned char Win_id)
{
    ISP_DRV_HANDLE pvVar1;
    IspAfSubWin_t *pIVar2;
    IspMidChData_t *pIVar4;
    IspAfSubWin_t *pIVar3;

    pIVar4 = g_tIspMidHandler.pChData[nCh];
    pvVar1 = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pAFWin != NULL)) && (pIVar4 != NULL)) && (((pvVar1 != (ISP_DRV_HANDLE)0x0 && ((pIVar4->tSrInfo).nWidth != 0)) && ((pIVar4->tSrInfo).nHeight != 0))))
    {
        pIVar2 = (pIVar4->tIspAttr).tAfWin.AfSubWin + Win_id;
        do
        {
            pIVar3 = (IspAfSubWin_t *)&pIVar2->y_start;
            pAFWin->start_x = pIVar2->x_start;
            pIVar2 = pIVar3;
            pAFWin = (MS_CAM_AF_WIN *)&pAFWin->start_y;
        } while (pIVar3 != (pIVar4->tIspAttr).tAfWin.AfSubWin + Win_id + 1);
    }
    else
    {
        __memzero(pAFWin,0x10);
    }
    return 0;
}

int CameraSetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    int iVar2;
    IspMidChData_t *pIVar3;

    pIVar3 = g_tIspMidHandler.pChData[nCh];
    handle = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pAFFilterAttr != NULL)) && (pIVar3 != NULL)) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        iVar2 = DrvIsp_SetAfFilterAttr(handle,(ISP_AF_FILTER_ATTR *)pAFFilterAttr);
        return iVar2;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1e) < 0)
    {
        CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x1cbb);
    }
    return 0;
}

int CameraGetAFFilterAttr(int nCh, MS_CAM_AF_FILTER_ATTR *pAFFilterAttr)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    int iVar2;
    IspMidChData_t *pIVar3;

    pIVar3 = g_tIspMidHandler.pChData[nCh];
    handle = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pAFFilterAttr != NULL)) && (pIVar3 != NULL)) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        iVar2 = DrvIsp_GetAfFilterAttr(handle,(ISP_AF_FILTER_ATTR *)pAFFilterAttr);
        return iVar2;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1e) < 0)
    {
        CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x1cd1);
    }
    return 0;
}

int CameraSetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    int iVar2;
    IspMidChData_t *pIVar3;

    pIVar3 = g_tIspMidHandler.pChData[nCh];
    handle = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pAFFilterSq != NULL)) && (pIVar3 != NULL)) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        iVar2 = DrvIsp_SetAfFilterSq(handle,(ISP_AF_FILTERSQ *)pAFFilterSq);
        return iVar2;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1e) < 0)
    {
        CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x1ce7);
    }
    return 0;
}

int CameraGetAFFilterSq(int nCh, MS_CAM_AF_SILTER_SQ *pAFFilterSq)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;
    int iVar2;
    IspMidChData_t *pIVar3;

    pIVar3 = g_tIspMidHandler.pChData[nCh];
    handle = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pAFFilterSq != NULL)) && (pIVar3 != NULL)) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        iVar2 = DrvIsp_GetAfFilterSq(handle,(ISP_AF_FILTERSQ *)pAFFilterSq);
        return iVar2;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1e) < 0)
    {
        CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x1cfd);
    }
    return 0;
}

int CameraGetAeInitStatus(int nCh, CusAeInitParam_t *pStatus)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    IspMidChData_t *pIVar4;
    MS_U32 local_4c;
    u32 GainMaxInfo;
    MS_U32 local_44;
    MS_U32 local_40;
    u32 local_3c;
    SensorShutterInfo_t ShutterInfo;
    SensorShutterInfo_t ShutterHdrShortInfo;

    local_3c = 0;
    pIVar4 = g_tIspMidHandler.pChData[nCh];
    if ((((nCh < 4) && (pIVar4 != NULL)) && (pStatus != NULL)) && (pIVar4->nSensorID < 5))
    {
        uVar1 = CameraIsp_GetVifChBySensorId(pIVar4->nSensorID);
        iVar2 = DrvSensorGetPlaneMode(pIVar4->nSensorID,&local_3c);
        if (iVar2 != 0)
        {
            local_3c = 0;
        }
        if (local_3c == 0)
        {
            iVar2 = DrvSensorGetShutterInfo(uVar1,&ShutterInfo);
            if ((iVar2 == 0) && (iVar2 = DrvSensorGetAEMinMaxGain(uVar1,&local_4c,&GainMaxInfo), iVar2 == 0))
            {
                ShutterHdrShortInfo = ShutterInfo;
                local_44 = local_4c;
                local_40 = GainMaxInfo;
LAB_0003b556:
                __memzero(pStatus,0x6c);
                pStatus->Size = 0x6c;
                pStatus->shutter = 300;
                pStatus->shutter_step = ShutterInfo.step;
                pStatus->shutter_min = ShutterInfo.min / 1000;
                pStatus->shutter_max = ShutterInfo.max / 1000;
                pStatus->sensor_gain_min = local_4c;
                pStatus->sensor_gain = GainMaxInfo;
                pStatus->sensor_gain_max = GainMaxInfo;
                pStatus->shutterHDRShort_step = ShutterHdrShortInfo.step;
                pStatus->shutterHDRShort_min = ShutterHdrShortInfo.min / 1000;
                pStatus->shutterHDRShort_max = ShutterHdrShortInfo.max / 1000;
                pStatus->sensor_gainHDRShort_min = local_44;
                pStatus->sensor_gainHDRShort_max = local_40;
                pStatus->isp_gain = 0x400;
                pStatus->isp_gain_max = 0x3fff;
                pStatus->FNx10 = 0x12;
                pStatus->fps = 0x1e;
                pStatus->AvgBlkX = (u32)(pIVar4->tIspAttr).tAeWin.u2BlkNum_x;
                pStatus->AvgBlkY = (u32)(pIVar4->tIspAttr).tAeWin.u2BlkNum_y;
                return 0;
            }
        }
        else
        {
            iVar2 = DrvSensorGetShutterInfo(uVar1,&ShutterHdrShortInfo);
            if ((iVar2 == 0) && (iVar2 = DrvSensorGetAEMinMaxGain(uVar1,&local_44,&local_40), iVar2 == 0))
            {
                uVar3 = DrvIsp_Vif_GetHdrChOffset();
                iVar2 = DrvSensorGetShutterInfo(uVar3 + uVar1,&ShutterInfo);
                if (iVar2 == 0)
                {
                    uVar3 = DrvIsp_Vif_GetHdrChOffset();
                    iVar2 = DrvSensorGetAEMinMaxGain(uVar3 + uVar1,&local_4c,&GainMaxInfo);
                    if (iVar2 == 0) goto LAB_0003b556;
                }
            }
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch:%u data:NULL\n",__FUNCTION__,nCh);
        }
    }
    return -1;
}

int CameraGetAeCurStatus(int nCh, CusAEInfo_t *pStatus)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    u32 u32Fps = 0;

    if ((nCh >= 4) || !pChData || !pStatus || (pChData->nSensorID > 4))
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nCh);
        return -1;
    }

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
    u32 uVar1;
    IspMidChData_t *pChData;

    pChData = g_tIspMidHandler.pChData[nCh];
    uVar1 = CameraIsp_GetVifChBySensorId(pChData->nSensorID);
    if (((nCh < 4) && (pChData != NULL)) && (pInput != NULL))
    {
        if ((int)(pChData->nFlagCus3A << 0x1e) < 0)
        {
            if (pInput->Change != 0)
            {
                (pChData->tAe).tAeOutput.Shutter = pInput->Shutter;
                (pChData->tAe).tAeOutput.SensorGain = pInput->SensorGain;
                (pChData->tAe).tAeOutput.IspGain = pInput->IspGain;
                (pChData->tAe).tAeOutput.ShutterHDR = pInput->ShutterHdrShort;
                (pChData->tAe).tAeOutput.SensorGainHDR = pInput->SensorGainHdrShort;
                (pChData->tAe).tAeOutput.IspGainHDR = pInput->IspGainHdrShort;
                (pChData->tAe).tAeOutput.i4BVx16384 = pInput->u4BVx16384;
                (pChData->tAe).tAeOutput.CurYx10 = pInput->AvgY * 10;
                (pChData->tAe).tAeOutput.AvgYx10 = pInput->AvgY * 10;
                (pChData->tAe).tAeOutput.CurY1x10 = pInput->AvgY * 10;
                (pChData->tAe).tAeOutput.AvgY1x10 = pInput->AvgY * 10;
                (pChData->tAe).tAeOutput.IsStable = MS_FALSE;
                (pChData->tAe).tAeOutput.IsReachBoundary = MS_FALSE;
                (pChData->tAe).tAeOutput.HistMaxY = 0;
                (pChData->tAe).tAeOutput.Change = pInput->Change;
                pChData->bForceIqUpdate = 1;
                (pChData->tAe).tAeOutput.FNx10 = (u16)pInput->FNx10;
                (pChData->tAe).tAeOutput.DebandFPS = pInput->DebandFPS;
                (pChData->tAe).tAeOutput.CurYx10 = pInput->WeightY;
                CameraIsp_SensorShutterGainCompensation(uVar1,pChData);
            }
            if (((((pChData->tAe).tAeOutput.Change == 0) || (-1 < (int)(pChData->nCtrlFlag << 0x1b))) || (CameraIsp_AddSensorShutterGainWorkQueue (uVar1,pChData,pChData->nFrameCount, (pChData->tIsp_3A_FrameCnt).uShutterFrmCntDiff, (pChData->tIsp_3A_FrameCnt).uGainFrmCntDiff), pChData->bChEnabled != 0)) && (((CameraIspAlgo_RefreshIqGainData(pChData), -1 < (int)(pChData->nCtrlFlag << 0x1f) || ((pChData->IqNE0).dummy2 == 0xdb)) || (CameraIsp_AddDGainWorkQueue (nCh,pChData,pChData->nFrameCount, (pChData->tIsp_3A_FrameCnt).uIspGainFrmCntDiff), pChData->bChEnabled != 0)) ))
            {
                if ((pChData->nCtrlFlag & 0x10) != 0)
                {
                    IspMidWorkExecute(&pChData->tIspMidWorkQ,pChData->nFrameCount, ISPMID_WORK_PARAM_TYPE_SENSOR,1);
                    CameraIsp_SensorAeNotify(uVar1,pChData,SENSOR_FRAME_ACTIVE);
                }
                return 0;
            }
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch:%u data:NULL\n",__FUNCTION__,nCh);
        }
    }
    return -1;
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
    u32 uVar1;
    IspMidChData_t *pIVar2;

    pIVar2 = g_tIspMidHandler.pChData[nCh];
    if (((nCh < 4) && (pIVar2 != NULL)) && (pParam != NULL))
    {
        if ((int)(pIVar2->nFlagCus3A << 0x1c) < 0)
        {
            if ((pParam->Change != 0) && ((pIVar2->nCtrlFlag & 0x20) != 0))
            {
                (pIVar2->tAwb).tAwbOutput.tGain.nRgain = (u16)pParam->R_gain;
                (pIVar2->tAwb).tAwbOutput.tGain.nGrgain = (u16)pParam->G_gain;
                (pIVar2->tAwb).tAwbOutput.tGain.nGbgain = (u16)pParam->G_gain;
                (pIVar2->tAwb).tAwbOutput.tGain.nBgain = (u16)pParam->B_gain;
                (pIVar2->tAwb).tAwbOutput.nColorTmp = (u16)pParam->ColorTmp;
                pIVar2->bForceIqUpdate = 1;
            }
            return 0;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch:%u data:NULL\n",__FUNCTION__,nCh);
        }
    }
    return -1;
}

int CameraSetAeWinBlock(int nCh, unsigned int nBlkNumX, unsigned int nBlkNumY)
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

    pChData->tIspAttr.tAeWin.u2BlkNum_x = nBlkNumX;
    pChData->tIspAttr.tAeWin.u2BlkNum_y = nBlkNumY;

    {
        ret_val = DrvIsp_SetAeWin(hIsp, &pChData->tIspAttr.tAeWin, &pChData->tIspAttr.tAeWinCrop, &pChData->tIspAttr.tAeWinCropMax);
    }

    return ret_val;
}

int CameraSetAeWinBlockRange(int nCh, RECT_t *pstRect)
{
    int ret;
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    if (pChData && !pChData->bChEnabled && hIsp)
    {
        RECT_t tOldAeWinCrop;
        u16 u2BlkSize_x = pChData->tIspAttr.tAeWin.u2BlkSize_x;
        u16 u2BlkSize_y = pChData->tIspAttr.tAeWin.u2BlkSize_y;

        memcpy(&tOldAeWinCrop, &pChData->tIspAttr.tAeWinCrop, sizeof(RECT_t));
        pChData->tIspAttr.tAeWin.u2BlkSize_x = 0;
        pChData->tIspAttr.tAeWin.u2BlkSize_y = 0;
        pChData->tIspAttr.tAeWinCrop.x = pstRect->x;
        pChData->tIspAttr.tAeWinCrop.y = pstRect->y;
        pChData->tIspAttr.tAeWinCrop.w = pstRect->w;
        pChData->tIspAttr.tAeWinCrop.h = pstRect->h;
        ret = DrvIsp_SetAeWin(hIsp, &pChData->tIspAttr.tAeWin, &pChData->tIspAttr.tAeWinCrop, &pChData->tIspAttr.tAeWinCropMax);
        if (ret == -1)
        {
            pChData->tIspAttr.tAeWin.u2BlkSize_x = u2BlkSize_x;
            pChData->tIspAttr.tAeWin.u2BlkSize_y = u2BlkSize_y;
            memcpy(&pChData->tIspAttr.tAeWinCrop, &tOldAeWinCrop, sizeof(RECT_t));
        }
        return ret;
    }
    return -1;
}

int CameraSetAwbWinBlock(int nCh, unsigned int nBlkNumX, unsigned int nBlkNumY, unsigned char acc_enh_ratio)
{
    ISP_DRV_HANDLE handle;
    int iVar1;
    IspMidChData_t *pIVar2;
    u16 uVar3;

    pIVar2 = g_tIspMidHandler.pChData[nCh];
    handle = DrvIsp_GetHandle();
    if (((nCh < 4) && (pIVar2 != NULL)) && (handle != (ISP_DRV_HANDLE)0x0))
    {
        if (nBlkNumX < 0x80)
        {
            if (nBlkNumX < 6)
            {
                nBlkNumX = 6;
            }
            uVar3 = (u16)nBlkNumX;
        }
        else
        {
            uVar3 = 0x80;
        }
        (pIVar2->tIspAttr).tAwbWin.u2BlkNum_x = uVar3;
        if (nBlkNumY < 0x5a)
        {
            if (nBlkNumY < 5)
            {
                nBlkNumY = 5;
            }
            uVar3 = (u16)nBlkNumY;
        }
        else
        {
            uVar3 = 0x5a;
        }
        (pIVar2->tIspAttr).tAwbWin.u2BlkNum_y = uVar3;
        (pIVar2->tIspAttr).tAwbWin.AccEnhanceRatio = acc_enh_ratio;
        iVar1 = DrvIsp_SetAwbWin(handle,(ISP_AWB_WIN *)&(pIVar2->tIspAttr).tAwbWin, (RECT_t *)&(pIVar2->tIspAttr).tAwbWinCrop, (RECT_t *)&(pIVar2->tIspAttr).tAwbWinCropMax);
        return iVar1;
    }
    return 0;
}

int CameraSetAwbWinBlockRange(int nCh, RECT_t *pstRect)
{
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[nCh];
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    int ret_val;
    RECT_t tOldAwbWinCrop;

    if (!pChData || pChData->bChEnabled || !hIsp)
        return -1;

    memcpy(&tOldAwbWinCrop, &pChData->tIspAttr.tAwbWinCrop, sizeof(RECT_t));

    pChData->tIspAttr.tAwbWinCrop.x = pstRect->x;
    pChData->tIspAttr.tAwbWinCrop.y = pstRect->y;
    pChData->tIspAttr.tAwbWinCrop.w = pstRect->w;
    pChData->tIspAttr.tAwbWinCrop.h = pstRect->h;

    ret_val = DrvIsp_SetAwbWin(hIsp, (ISP_AWB_WIN *)&pChData->tIspAttr.tAwbWin, &pChData->tIspAttr.tAwbWinCrop, &pChData->tIspAttr.tAwbWinCropMax);
    if (ret_val == -1)
        memcpy(&pChData->tIspAttr.tAwbWinCrop, &tOldAwbWinCrop, sizeof(RECT_t));

    return ret_val;
}

int CameraGetAwbWinBlock(int nCh, unsigned int *pnBlkNumX, unsigned int *pnBlkNumY, unsigned char *pacc_enh_ratio)
{
    ISP_DRV_HANDLE pvVar1;
    IspMidChData_t *pIVar2;

    pIVar2 = g_tIspMidHandler.pChData[nCh];
    pvVar1 = DrvIsp_GetHandle();
    if ((((nCh < 4) && (pIVar2 != NULL)) && (pvVar1 != (ISP_DRV_HANDLE)0x0)) && (((pnBlkNumX != NULL && (pnBlkNumY != NULL)) && (pacc_enh_ratio != NULL)) ))
    {
        *pnBlkNumX = (u32)(pIVar2->tIspAttr).tAwbWin.u2BlkNum_x;
        *pnBlkNumY = (u32)(pIVar2->tIspAttr).tAwbWin.u2BlkNum_y;
        *pacc_enh_ratio = (pIVar2->tIspAttr).tAwbWin.AccEnhanceRatio;
    }
    return 0;
}

int CameraSetHistoWins(int nCh, const MS_CAM_AE_HIST_WIN *pHistoWin)
{
    ISP_DRV_HANDLE handle;
    int iVar1;
    IspMidChData_t *pIVar2;
    ISP_HISTO_WIN isp_histo_win;

    pIVar2 = g_tIspMidHandler.pChData[nCh];
    *(u32 *)&isp_histo_win = nCh;
    *(u32 *)((char *)&isp_histo_win + 4) = pHistoWin;
    handle = DrvIsp_GetHandle();
    if (nCh < 4)
    {
        if (pHistoWin == NULL)
        {
            iVar1 = 0;
        }
        else if (pIVar2 == NULL)
        {
            iVar1 = 0;
        }
        else
        {
            iVar1 = 0;
            if (handle != (ISP_DRV_HANDLE)0x0)
            {
                isp_histo_win.u2Stawin_x_offset = pHistoWin->u2Stawin_x_offset;
                isp_histo_win.u2Stawin_x_size = pHistoWin->u2Stawin_x_size;
                isp_histo_win.u2Stawin_y_offset = pHistoWin->u2Stawin_y_offset;
                isp_histo_win.u2Stawin_y_size = pHistoWin->u2Stawin_y_size;
                iVar1 = DrvIsp_SetHistoWins(handle,&isp_histo_win,(u32)pHistoWin->u2WinIdx);
            }
        }
    }
    else
    {
        iVar1 = 0;
    }
    return iVar1;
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

int CameraSetEarlyAeDone(int nCh, MS_CAM_EARLY_AE_DONE_T *ptIspEarlyAeDone)
{
    ISP_DRV_HANDLE pvVar1;
    u32 uVar2;
    IspMidChData_t *pChData;

    pChData = g_tIspMidHandler.pChData[nCh];
    pvVar1 = DrvIsp_GetHandle();
    if ((((nCh < 4) && (ptIspEarlyAeDone != NULL)) && (pChData != NULL)) && (pvVar1 != (ISP_DRV_HANDLE)0x0))
    {
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
        if (ptIspEarlyAeDone->bCamEarlyAeDoneEn == 0)
        {
            uVar2 = pChData->nFlagCus3A & 0xffffff7f;
        }
        else
        {
            uVar2 = pChData->nFlagCus3A | 0x80;
        }
        pChData->nFlagCus3A = uVar2;
        (pChData->tIspAttr).nIspEarlyAeDoneRatio = ptIspEarlyAeDone->nCamEarlyAeDoneRatio;
        CameraIspAlgo_3A_StatisticInit(pChData,&pChData->tIspAttr);
        if (g_tIspMidHandler.nCmdQBufMode != 0)
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
        }
    }
    return 0;
}

int CameraIsp_EnableChannel3A(unsigned int nSerialCh, Cus3AEnable_t *pEn)
{
    u8 uVar1;
    u32 uVar2;
    IspMidChData_t *pChData;

    pChData = g_tIspMidHandler.pChData[nSerialCh];
    if (3 < nSerialCh)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("%s, ch:%u out-of-range!\n",__FUNCTION__,nSerialCh);
        }
        return -1;
    }
    if ((pChData == NULL) || (pChData->bChEnabled == 0))
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
        {
            return 0;
        }
        CamOsPrintf("%s, ch:%u data:%p\n",__FUNCTION__,nSerialCh,pChData);
        return 0;
    }
    uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
    if (uVar1 == 1)
    {
        uVar2 = g_Cus3ABypassMode & 2;
    }
    else
    {
        uVar2 = g_Cus3ABypassMode & 1;
    }
    if (uVar2 != 0)
    {
        return 0;
    }
    if ((pEn == NULL) || (pEn->bAE == 0))
    {
        pChData->nFlagCus3A = pChData->nFlagCus3A & 0xfffffffd;
        if (pEn != NULL) goto LAB_0003870e;
LAB_00038720:
        pChData->nFlagCus3A = pChData->nFlagCus3A & 0xfffffff7;
        if (pEn != NULL) goto LAB_0003872e;
    }
    else
    {
        pChData->nFlagCus3A = pChData->nFlagCus3A | 2;
LAB_0003870e:
        if (pEn->bAWB == 0) goto LAB_00038720;
        pChData->nFlagCus3A = pChData->nFlagCus3A | 8;
LAB_0003872e:
        if (pEn->bAF != 0)
        {
            uVar2 = pChData->nFlagCus3A | 0x10;
            goto LAB_00038744;
        }
    }
    uVar2 = pChData->nFlagCus3A & 0xffffffef;
LAB_00038744:
    pChData->nFlagCus3A = uVar2;
    CameraIsp_3A_FrameCntInit(pChData,nSerialCh);
    return 0;
}

int CameraIsp_EnableCus3A(unsigned int nSerialCh, Cus3AEnable_t *pEn)
{
    u32 uVar1;

    if (3 < nSerialCh)
    {
        uVar1 = IspLogGetEn();
        if (uVar1 & 0x2)
        {
            CamOsPrintf("%s, ch:%u out-of-range!\n","CameraIsp_EnableCus3A",nSerialCh);
        }
        return -1;
    }
    if ((pEn == NULL) || (pEn->bAE == 0))
    {
        g_tIspMidHandler.nFlagCus3A[nSerialCh] &= 0xfffffffd;
        if (pEn != NULL) goto LAB_000387b6;
LAB_000387c8:
        g_tIspMidHandler.nFlagCus3A[nSerialCh] &= 0xfffffff7;
        if (pEn != NULL) goto LAB_000387d6;
    }
    else
    {
        g_tIspMidHandler.nFlagCus3A[nSerialCh] |= 2;
LAB_000387b6:
        if (pEn->bAWB == 0) goto LAB_000387c8;
        g_tIspMidHandler.nFlagCus3A[nSerialCh] |= 8;
LAB_000387d6:
        if (pEn->bAF != 0)
        {
            uVar1 = g_tIspMidHandler.nFlagCus3A[nSerialCh] | 0x10;
            goto LAB_000387ec;
        }
    }
    uVar1 = g_tIspMidHandler.nFlagCus3A[nSerialCh] & 0xffffffef;
LAB_000387ec:
    g_tIspMidHandler.nFlagCus3A[nSerialCh] = uVar1;
    CameraIsp_EnableChannel3A(nSerialCh,pEn);
    if ((pEn != NULL) && (uVar1 = IspLogGetEn(), (uVar1 & 0x1) != 0))
    {
        CamOsPrintf("%s AE=%d, AWB=%d, AF=%d\n","CameraIsp_EnableCus3A",(u32)pEn->bAE,(u32)pEn->bAWB, (u32)pEn->bAF);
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

int CameraIsp_GetFrameMetaDataInfo(unsigned int nSerialCh, MS_CAM_ISP_FRAME_META_INFO_T *ptFrameMetaInfo)
{
    u16 u16PtsDataIndex;
    int bRet = -1;

    if ((nSerialCh >= 4) || !ptFrameMetaInfo)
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

int CameraIspEnableIrq(CameraIrqMode_e eMode, unsigned int u32Enable)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    return DrvIsp_EnableIrq(hIsp, (IspIrqMode_e)eMode, u32Enable);
}

int CameraIspCheckIrq(CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();

    return DrvIsp_CheckIrq(hIsp, (IspIrqMode_e)eMode, (IspIrqStatus_e *)eStatus);
}

int CameraIsp_GetIrqNum(unsigned int *pIrqNum)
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

int CameraIspAssignMetadataBuffer(unsigned int nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer)
{
    int nRet = 0;
    IspMidChData_t *pChData;
    u8 u8WinIdx;
    unsigned int nCopySize = 0x1B00;
    MS_CAM_AF_ROI_MODE stAfRoiMode;

    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);

    if (nSerialCh >= 4)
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

inline void CameraIsp_TriggerFrameEvent(unsigned int nSerialCh, unsigned int nType)
{
    IspmidFrameEvent(nSerialCh, nType);
}

inline void CameraIsp_TriggerAlgoEvent(unsigned int nSerialCh, CUS3A_ALGO_TYPE_e eType, unsigned char bEn)
{
    IspmidAlgoEvent(nSerialCh, eType, bEn);
}

int CameraISP_ImageGetResolution(unsigned int u32channel, unsigned int u32Node, unsigned int *pu32width, unsigned int *pu32height, unsigned int *pu32PixelDepth)
{
    IspMidChData_t *pChData;

    *pu32width = 0;
    *pu32height = 0;

    if (u32channel >= 4)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8427);
        return -1;
    }

    pChData = g_tIspMidHandler.pChData[u32channel];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8434);
        return -1;
    }

    switch (u32Node)
    {
    case 2:
        *pu32width = pChData->tIspAttr.tCrop.w;
        *pu32height = pChData->tIspAttr.tCrop.h;
        *pu32PixelDepth = ISP_DATAPRECISION_16;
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

int CameraISP_ImageStoreGetCounter(unsigned int u32Channel, unsigned int *pu32IspImageStoreCounter)
{
    IspMidChData_t *pChData;

    if (u32Channel >= 4)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8467);
        return -1;
    }

    pChData = g_tIspMidHandler.pChData[u32Channel];
    if (!pChData || !pChData->bChEnabled)
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8475);
        return -1;
    }

    *pu32IspImageStoreCounter = pChData->nIspImageStoreCounter & 0x7FFFFFFF;

    return 0;
}

inline void CameraISP_ImageStoreDoneProc(void *pData, void *pParam)
{
    u32 uVar1;
    ISP_DRV_HANDLE handle;

    if ((pData == NULL) || (*(char *)((int)pData + 0x15b58) == 0))
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x212d);
            return;
        }
    }
    else
    {
        if (*(int *)((int)pData + 0x15ea4) == 1)
        {
            handle = DrvIsp_GetHandle();
            DrvIsp_ExtWdmaActDisable(handle,ISP_WDMA_ISP_OUT,1);
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
            {
                CamOsPrintf("\n[YUV ImageStoreDone]\n");
            }
        }
        *(int *)((int)pData + 0x15ea4) = *(int *)((int)pData + 0x15ea4) + 1;
    }
}

unsigned char CameraIspCheckExtDmaRequestFromTool(unsigned int nCh, unsigned int *pAddr)
{
    return 0;
}

int CameraISP_ImageStoreEnable(unsigned int u32Channel, unsigned int u32Enable, unsigned int u32PhysicalAddr, unsigned int u32Width, unsigned int u32Height, unsigned int u32Node)
{
    MS_BOOL MVar1;
    u8 uVar2;
    ISP_DRV_HANDLE handle;
    u32 uVar3;
    int iVar4;
    char *a0;
    u32 a3;
    WDMA_PATH eExtWdmaPath;
    IspMidChData_t *pData;
    u16 local_78;
    CameraRawStoreCfg_t tRawStoreCfg;

    pData = g_tIspMidHandler.pChData[u32Channel];
    handle = DrvIsp_GetHandle();
    if (((3 < u32Channel) || (pData == NULL)) || (pData->bChEnabled == 0))
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
        {
            CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x2169);
        }
        goto LAB_00039490;
    }
    if (u32Enable == 0)
    {
        iVar4 = DrvIsp_IsExtWdma2();
        if (((iVar4 == 0) && (iVar4 = DrvIsp_IsExtWdma420(), iVar4 == 0)) || (u32Node != 2))
        {
            if (7 < u32Node) goto LAB_00039698;
        }
        else
        {
            u32Node = 0;
        }
        uVar3 = 1 << (u32Node & 0xff);
        if ((uVar3 & 0xd4) == 0)
        {
            if ((int)(uVar3 << 0x1f) < 0)
            {
                CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_NULL);
                DrvIsp_RawStorePipeDisable(handle,0);
                DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_WDMA0_DONE,(DrvIspCallback)0x0,NULL);
                if (g_tIspMidHandler.nCmdQBufMode != 0)
                {
                    CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
                }
                CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
            }
        }
        else
        {
            if (u32Node == 4)
            {
                eExtWdmaPath = ISP_WDMA_ISP_OUT;
            }
            else
            {
                eExtWdmaPath = ISP_WDMA_RGBIR_IN;
            }
            DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_OUT_DMA_DONE,(DrvIspCallback)0x0,NULL);
            uVar2 = IspMid_IsFrameMode(pData->eRunningMode);
            if (uVar2 == 0)
            {
                DrvIsp_ExtWdmaActDisable(handle,eExtWdmaPath,1);
            }
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
            {
                CamOsPrintf("Disable ISP ExtWDMA\n");
            }
        }
LAB_00039698:
        iVar4 = 0;
        pData->nIspImageStoreCounter = 0;
    }
    else
    {
        switch(u32Node)
        {
            case 0:
            case 1:
            case 2:
            case 3:
            if ((((pData->tIspAttr).tCrop.w + 3 & 0xfffffffc) == u32Width) && ((pData->tIspAttr).tCrop.h == u32Height))
            {
                if (u32Node != 2) goto LAB_0003956e;
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                {
                    a0 = "[%s] I6e don\'t support P0TAIL raw capture via DMA6! Please use P0HEAD node to capture\n" ;
LAB_00039566:
                    CamOsPrintf(a0,__FUNCTION__);
                }
            }
            else
            {
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                {
                    CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x2180);
                }
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                {
                    uVar3 = (pData->tIspAttr).tCrop.h;
                    a3 = (pData->tIspAttr).tCrop.w;
                    override_prt_39544_81618e1d: CamOsPrintf("Input w,h=%d,%d, Ch w,h=%d,%d\n",u32Width,u32Height,a3,uVar3);
                }
            }
            break;
            case 4:
            case 5:
            case 6:
            case 7:
            if ((((pData->tIspAttr).u16IQWidth + 3 & 0xfffffffc) == u32Width) && ((pData->tIspAttr).u16IQHeight == u32Height))
            {
                iVar4 = DrvIsp_IsExtWdma420();
                if (((iVar4 == 0) || (u32Node != 4)) || (MVar1 = DrvIsp_IsExtWdmaActEnable(handle), MVar1 == 0)) goto LAB_00039572;
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                {
                    a0 = "[%s] DMA420 is NOT available!!!\n";
                    goto LAB_00039566;
                }
            }
            else
            {
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                {
                    CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x2193);
                }
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                {
                    uVar3 = (u32)(pData->tIspAttr).u16IQHeight;
                    a3 = (u32)(pData->tIspAttr).u16IQWidth;
                    goto override_prt_39544_81618e1d;
                }
            }
            break;
            default:
LAB_0003956e:
            if (1 < u32Node)
            {
LAB_00039572:
                iVar4 = DrvIsp_IsExtWdma420();
                if ((iVar4 == 0) || (u32Node != 4))
                {
                    DrvIsp_RegisterCallback (handle,eISP_CB_TYPE_ISP_OUT_DMA_DONE,CameraISP_ImageStoreDoneProc,pData);
                }
            }
            iVar4 = DrvIsp_IsExtWdma420();
            if (((iVar4 == 0) || (u32Node != 4)) || (uVar2 = IspMid_IsFrameMode(pData->eRunningMode), uVar2 != 1))
            {
                __memzero(&tRawStoreCfg,0x48);
                local_78 = (u16)u32Enable;
                tRawStoreCfg.nPitch[0] = u32Width << 1;
                tRawStoreCfg.nIsRawStoreAutoMode = 1;
                u32PhysicalAddr = u32PhysicalAddr + 0xf & 0x7ffffff0;
                tRawStoreCfg.ePixelFmt = eCameraPixelFormat_Bayer16BPP;
                tRawStoreCfg.nHeight = u32Height;
                tRawStoreCfg.eBayerID = eCamerBayerID_RG;
                tRawStoreCfg.nIsRawStoreRingMode = 0;
                tRawStoreCfg.u16DmaEn = local_78;
                tRawStoreCfg.eExtWdmaFmtDomainMode = E_CAMERA_DOMAIN_YUV422_PACK;
                tRawStoreCfg.u16CropEn = local_78;
                tRawStoreCfg.tExtWdmaCrop.x = 0;
                tRawStoreCfg.tExtWdmaCrop.y = 0;
                tRawStoreCfg.tExtWdmaCrop.height = u32Height;
                tRawStoreCfg.nPitch[1] = tRawStoreCfg.nPitch[0];
                tRawStoreCfg.nWidth = u32Width;
                tRawStoreCfg.nPhysAddr[0] = u32PhysicalAddr;
                tRawStoreCfg.nPhysAddr[1] = u32PhysicalAddr;
                tRawStoreCfg.tExtWdmaCrop.width = u32Width;
                CameraRawStore(u32Channel,u32Node,&tRawStoreCfg);
            }
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
            {
                CamOsPrintf("ISP ExtWDMA width:%d, height:%d, u32PhysicalAddr:0x%x\n",u32Width,u32Height, u32PhysicalAddr);
            }
            goto LAB_00039698;
        }
LAB_00039490:
        iVar4 = -1;
    }
    return iVar4;
}

void CameraIsp_HdrPipeRdmaDoneProc(void *pData, void *pParam)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = (IspMidChData_t *)pData;
    CameraRawStoreCfg_t tRawStoreCfg;
    CameraRawFetchCfg_t tRawFetchCfg;

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8716);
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
    struct MHAL_CMDQ_CmdqInterface_s *pMVar1;
    struct MHAL_CMDQ_CmdqInterface_s *pCmdqIF;
    u8 uVar2;
    ISP_DRV_HANDLE handle;
    u32 uVar3;

    handle = DrvIsp_GetHandle();
    if (((pData == NULL) || (*(char *)((int)pData + 0x15b58) == 0)) || (uVar2 = IspMid_IsEnableHdrPipe(*(CameraMode_e *)((int)pData + 0x10)), uVar2 == 0))
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
        {
            CamOsPrintf("%s, line:%d error!\n",__FUNCTION__,0x2244);
            return;
        }
        return;
    }
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    pCmdqIF = g_tIspMidHandler.pLocalMhalCmdQ;
    pMVar1 = g_tIspMidHandler.pCurMhalCmdQ;
    uVar3 = *(u32 *)((int)pData + 0x15ea4);
    if ((int)uVar3 < 0)
    {
        if (((uVar3 & 0x7fffffff) == 0) && (*(int *)((int)pData + 0x15ea8) != 0))
        {
            if (g_tIspMidHandler.pLocalMhalCmdQ != NULL)
            {
                g_tIspMidHandler.pCurMhalCmdQ = g_tIspMidHandler.pLocalMhalCmdQ;
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
                DrvIsp_ClrCmdqIrq(handle,0x100);
                CameraIspAddCmdqWaitEventCmd(pCmdqIF,E_ISP_CMDQ_IRQ_RDMA1_DONE);
                DrvIsp_ClrCmdqIrq(handle,0x100);
                DrvIsp_RawFetchPitchAddrConfig (handle,1,g_tIspMidHandler.tP1Buf.nWidth,g_tIspMidHandler.tP1Buf.nHeight, *(u32 *)((int)pData + 0x15bc8),*(u32 *)((int)pData + 0x15ea8),0,0, g_tIspMidHandler.tP1Buf.nPitch,0);
                DrvIsp_SetDebugFenceID(handle,5,0xaa);
                CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
                g_tIspMidHandler.pCurMhalCmdQ = pMVar1;
            }
            *(int *)((int)pData + 0x15ea4) = *(int *)((int)pData + 0x15ea4) + 1;
        }
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1c) < 0)
        {
            CamOsPrintf("\n[%s] Pipe1 RDMA 1st",__FUNCTION__);
        }
    }
    else
    {
        if (uVar3 == 0) goto LAB_000399da;
        if (g_tIspMidHandler.pLocalMhalCmdQ != NULL)
        {
            g_tIspMidHandler.pCurMhalCmdQ = g_tIspMidHandler.pLocalMhalCmdQ;
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
            DrvIsp_ClrCmdqIrq(handle,0x100);
            CameraIspAddCmdqWaitEventCmd(pCmdqIF,E_ISP_CMDQ_IRQ_RDMA1_DONE);
            DrvIsp_ClrCmdqIrq(handle,0x100);
            DrvIsp_RawFetchPitchAddrConfig (handle,1,g_tIspMidHandler.tP1Buf.nWidth,g_tIspMidHandler.tP1Buf.nHeight, *(u32 *)((int)pData + 0x15bc8),g_tIspMidHandler.tP1Buf.nMiuAddr,1,1, g_tIspMidHandler.tP1Buf.nPitch,0);
            DrvIsp_SetDebugFenceID(handle,5,0);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            g_tIspMidHandler.pCurMhalCmdQ = pMVar1;
        }
        DrvIsp_RegisterCallback(handle,eISP_CB_TYPE_ISP_RDMA1_DONE,(DrvIspCallback)0x0,NULL);
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1c) < 0)
        {
            CamOsPrintf("\n[%s] Pipe1 RDMA DONE",__FUNCTION__);
        }
        *(int *)((int)pData + 0x15ea4) = *(int *)((int)pData + 0x15ea4) + 1;
    }
    *(int *)((int)pData + 0x15eac) = *(int *)((int)pData + 0x15eac) + 1;
LAB_000399da:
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
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8858);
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
                g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;
            }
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
            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;
        }
        pChData->nIspImageStoreCounter &= 0x7FFFFFFF;
        DrvIsp_RegisterCallback(hIsp, eISP_CB_TYPE_ISP_WDMA1_DONE, NULL, NULL);
        ISPMID_INFO("\n[%s] Pipe1 WDMA DONE", __FUNCTION__);
    }

    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
}

int CameraIsp_CaptureHdrPipeRawImage(unsigned int u32nChannel, unsigned int u32Enable, unsigned int u32PhysicalAddress, unsigned int u32Width, unsigned int u32Height, unsigned int u32PixelDepth)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[u32nChannel];

    if (!pChData || !pChData->bChEnabled || !IspMid_IsEnableHdrPipe(pChData->eRunningMode) || (IspMid_IsFrameMode(pChData->eRunningMode) == 1))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 0x22e4);
        return -1;
    }

    if ((pChData->tIspAttr.tCrop.w != u32Width) || (pChData->tIspAttr.tCrop.h != u32Height) || (pChData->tIspAttr.eIspDataPrecision != u32PixelDepth))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 0x22ea);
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
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 8981);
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

int CameraIsp_CaptureRawImage(unsigned int u32nChannel, unsigned int u32Pipe, unsigned int u32PhysicalAddress)
{
    ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
    IspMidChData_t *pChData = g_tIspMidHandler.pChData[u32nChannel];

    if (!pChData || !pChData->bChEnabled || (IspMid_IsFrameMode(pChData->eRunningMode) == 1))
    {
        ISPMID_ERR("%s, line:%d error!\n", __FUNCTION__, 9018);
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
                CamOsPrintf("[%s] CmdQ buffer write overflow!!!\n",__FUNCTION__);
                return;
            }
        }
    }
}

static inline void CameraCmdqBufModeRegW(struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal)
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
                CamOsPrintf("[%s] CmdQ buffer write overflow!!!\n",__FUNCTION__);
                return;
            }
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
    switch (eIspCmdqIfCbMode)
    {
        case E_ISP_CMDQIF_CB_NULL:
            memset(&g_tIspMidHandler.tIspCmdQ, 0, sizeof(IspCmdqIf_t));
            CameraChangeIspRegCmdqIF(NULL);
            break;
        case E_ISP_CMDQIF_CB_CMDQ_MODE:
            g_tIspMidHandler.tIspCmdQ.RegW = CameraCmdqRegW;
            g_tIspMidHandler.tIspCmdQ.RegWM = CameraCmdqRegWM;
            g_tIspMidHandler.tIspCmdQ.RegWMaskMulti = CameraCmdqRegWMaskMulti;
            g_tIspMidHandler.tIspCmdQ.RegPollWait = CameraCmdqPollWait;
            g_tIspMidHandler.tIspCmdQ.CmdDelay = CameraCmdqCmdDelay;
            CameraChangeIspRegCmdqIF(&g_tIspMidHandler.tIspCmdQ);
            break;
        case E_ISP_CMDQIF_CB_CMDQ_BUF_MODE:
        default:
            g_tIspMidHandler.tIspCmdQ.RegW = CameraCmdqBufModeRegW;
            g_tIspMidHandler.tIspCmdQ.RegWM = CameraCmdqBufModeRegWM;
            g_tIspMidHandler.tIspCmdQ.RegWMaskMulti = CameraCmdqBufModeRegWMaskMulti;
            g_tIspMidHandler.tIspCmdQ.RegPollWait = NULL;
            g_tIspMidHandler.tIspCmdQ.CmdDelay = NULL;
            CameraChangeIspRegCmdqIF(&g_tIspMidHandler.tIspCmdQ);
            break;
    }
}


IspCmdqIf_t *CameraChangeIspRegCmdqIF(IspCmdqIf_t *pNew)
{
    return DrvIsp_ChangeCmdqIF(DrvIsp_GetHandle(), pNew);
}

MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(MHAL_CMDQ_CmdqInterface_t *pNew, unsigned char bCmdQBufEn)
{
    struct MHAL_CMDQ_CmdqInterface_s *pMVar1;
    u32 uVar2;

    pMVar1 = g_tIspMidHandler.pCurMhalCmdQ;
    uVar2 = (u32)bCmdQBufEn;
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    g_tIspMidHandler.pCurMhalCmdQ = pNew;
    g_tIspMidHandler.nCmdQBufMode = uVar2;
    if (uVar2 == 0)
    {
        if (pNew == NULL)
        {
            __memzero(&g_tIspMidHandler.tIspCmdQ,0x14);
            CameraChangeIspRegCmdqIF(NULL);
        }
        else
        {
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
        }
    }
    else
    {
        CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
    }
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    return pMVar1;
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
    if (g_tIspMidHandler.pLocalMhalCmdQ != NULL)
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
    u32 uVar2;
    int iVar3;
    BufHandle pvVar4;
    char *p0;
    ISP_DRV_HANDLE handle;
    u32 nReqSize;
    u32 u32Event;
    IspMidHandle_t *pIVar5;
    u32 nPhysAddr;
    u32 nVirtAddr;
    u32 nMiuAddr;

    nPhysAddr = 0;
    nVirtAddr = 0;
    nMiuAddr = 0;
    if ((((pOpenAttr != NULL) && (pChData != NULL)) && (g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr == 0)) && (g_tIspMidHandler.hCmdQBufPoolHandler == (BufPoolHandle)0x0))
    {
        uVar2 = DrvIsp_GetCmdqBuffSizePerFrame();
        nReqSize = uVar2 << 1;
        iVar3 = CameraAllocDmaBuffer (pOpenAttr->ptMemAlloc,"ISP_CMDQ",nReqSize,&nPhysAddr,&nVirtAddr,&nMiuAddr, 1);
        if (iVar3 == 0)
        {
            if (nReqSize != 0)
            {
                __memzero((void *)nVirtAddr,nReqSize);
            }
            g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr = nMiuAddr;
            u32Event = 0;
            g_tIspMidHandler.tCmdQBufPoolInfo.nVirt = nVirtAddr;
            g_tIspMidHandler.tCmdQBufPoolInfo.nPhysAddr = nPhysAddr;
            g_tIspMidHandler.tCmdQBufPoolInfo.nWidth = 0;
            g_tIspMidHandler.tCmdQBufPoolInfo.nHeight = 0;
            g_tIspMidHandler.tCmdQBufPoolInfo.nPitch = 0;
            g_tIspMidHandler.tCmdQBufPoolInfo.nBufSize = nReqSize;
            g_tIspMidHandler.hCmdQBufPoolHandler = BufPoolInit(2,uVar2,nPhysAddr,nVirtAddr,nMiuAddr);
            pIVar5 = &g_tIspMidHandler;
            if (g_tIspMidHandler.hCmdQBufPoolHandler != (BufPoolHandle)0x0)
            {
                g_tIspMidHandler.u32CmdQBufWritePtr = 1;
                g_tIspMidHandler.u32CmdQBufPoolMaxSize = uVar2;
                while( true )
                {
                    pvVar4 = BufPoolGet(g_tIspMidHandler.hCmdQBufPoolHandler);
                    pIVar5->hRefCmdQBufHandler[0] = pvVar4;
                    g_tIspMidHandler.bCmdQBufdirty[u32Event] = 0;
                    pIVar5->u32RefCmdQWriteBufIndex[0] = 0;
                    uVar2 = IspLogGetEn();
                    if ((int)(uVar2 << 0x1c) < 0)
                    {
                        pvVar4 = pIVar5->hRefCmdQBufHandler[0];
                        uVar2 = BufGetVirtAddr(pvVar4);
                        CamOsPrintf("[%s]WrPtr:%d, Ref:0x%x, BufVir:0x%x\n",__FUNCTION__,u32Event, pvVar4,uVar2);
                    }
                    pIVar5 = (IspMidHandle_t *)&pIVar5->tGlobalLock;
                    if (u32Event != 0) break;
                    u32Event = 1;
                }
                uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
                if (uVar1 != 0)
                {
                    return 0;
                }
                handle = DrvIsp_GetHandle();
                DrvIsp_ForceCmdqIrq(handle,u32Event,0);
                DrvIsp_ForceCmdqIrq(handle,4,0);
                DrvIsp_ClrCmdqIrq(handle,u32Event);
                DrvIsp_ClrCmdqIrq(handle,4);
                DrvIsp_MaskCmdqIrq(handle,u32Event,0);
                CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
                CameraChangeMhalCmdqIF(NULL,(u8)u32Event);
                CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
                gu16CmdIspDmaFenceId = 0;
                gu16CmdIspIdleFenceId = gu16CmdIspDmaFenceId;
                uVar2 = IspLogGetEn();
                if (-1 < (int)(uVar2 << 0x1c))
                {
                    return 0;
                }
                CamOsPrintf("====== [%s] SUCCESS ======\n\n",__FUNCTION__);
                return 0;
            }
            p0 = "CameraIspCmdqBuffer_Init Fail by BufPoolInit is NULL; BUG_ON(1)";
            g_tIspMidHandler.hCmdQBufPoolHandler = (BufPoolHandle)0x0;
        }
        else
        {
            __memzero(&g_tIspMidHandler.tCmdQBufPoolInfo,0x1c);
            p0 = "CameraIspCmdqBuffer_Init Fail by Memory allocate is FAIL; BUG_ON(1)";
        }
        CamOsPanic(p0);
    }
    return -1;
}

int CameraIspCmdqBuffer_DeInit(IspMidChData_t *pChData)
{
    u8 uVar1;
    ISP_DRV_HANDLE handle;
    u32 uVar2;

    if (pChData != NULL)
    {
        if (g_tIspMidHandler.hCmdQBufPoolHandler != (BufPoolHandle)0x0)
        {
            BufPoolRelease(g_tIspMidHandler.hCmdQBufPoolHandler);
            g_tIspMidHandler.hCmdQBufPoolHandler = (BufPoolHandle)0x0;
        }
        if (g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr != 0)
        {
            CameraFreeDmaBuffer(g_tIspMidHandler.tCmdQBufPoolInfo.nMiuAddr, g_tIspMidHandler.tCmdQBufPoolInfo.nVirt, g_tIspMidHandler.tCmdQBufPoolInfo.nBufSize);
            __memzero(&g_tIspMidHandler.tCmdQBufPoolInfo,0x1c);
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
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1c) < 0)
            {
                CamOsPrintf("\n====== [%s] SUCCESS ======\n",__FUNCTION__);
            }
        }
        return 0;
    }
    return -1;
}

int CameraIspCmdqBuffer_GetNextWrBufPtr(IspMidChData_t *pChData)
{
    u32 uVar1;
    u32 uVar2;
    void *__src;
    BufHandle pvVar3;
    void *__dest;
    void *pvVar4;

    if ((pChData == NULL) || (g_tIspMidHandler.hCmdQBufPoolHandler == (BufPoolHandle)0x0))
    {
        return -1;
    }
    if ((g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] == 1) && (g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr] != 0))
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1c) < 0)
        {
            CamOsPrintf("[%d] %d\n",g_tIspMidHandler.u32CmdQBufWritePtr, g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr]);
        }
        __src = (void *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler [g_tIspMidHandler.u32CmdQBufWritePtr]);
        pvVar4 = (void *)g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
    }
    else
    {
        pvVar4 = NULL;
        __src = pvVar4;
    }
    g_tIspMidHandler.u32CmdQBufWritePtr = g_tIspMidHandler.u32CmdQBufWritePtr + 1 & 1;
    pvVar3 = BufPoolGet(g_tIspMidHandler.hCmdQBufPoolHandler);
    if (pvVar3 == (BufHandle)0x0)
    {
        BufPoolPut(g_tIspMidHandler.hCmdQBufPoolHandler, g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr]);
        uVar2 = g_tIspMidHandler.u32CmdQBufWritePtr;
        pvVar3 = BufPoolGet(g_tIspMidHandler.hCmdQBufPoolHandler);
        uVar1 = g_tIspMidHandler.u32CmdQBufWritePtr;
        g_tIspMidHandler.hRefCmdQBufHandler[uVar2] = pvVar3;
        if (g_tIspMidHandler.hRefCmdQBufHandler[uVar1] == (BufHandle)0x0)
        {
            return -1;
        }
    }
    else
    {
        g_tIspMidHandler.hRefCmdQBufHandler[g_tIspMidHandler.u32CmdQBufWritePtr] = pvVar3;
    }
    uVar2 = g_tIspMidHandler.u32CmdQBufWritePtr;
    g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 0;
    g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2] = 0;
    __dest = (void *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[uVar2]);
    if (pvVar4 != NULL)
    {
        if (__src == NULL)
        {
            return 0;
        }
        if (__dest != NULL)
        {
            memcpy(__dest,__src,(int)pvVar4 << 3);
            uVar2 = g_tIspMidHandler.u32CmdQBufWritePtr;
            g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 1;
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2] = g_tIspMidHandler.u32RefCmdQWriteBufIndex[uVar2] + (int)pvVar4;
            return 0;
        }
        return 0;
    }
    return 0;
}

int CameraIspCmdqBuffer_FinishBufferWrite(IspMidChData_t *pChData)
{
    int nRet = 0;
    u32 u32WrSize;

    if (!pChData || !g_tIspMidHandler.hCmdQBufPoolHandler)
        return -1;
    if (!IspMid_IsFrameMode(pChData->eRunningMode))
    {
        if (g_tIspMidHandler.pLocalMhalCmdQ)
        {
            ISP_DRV_HANDLE hIsp = DrvIsp_GetHandle();
            MHAL_CMDQ_CmdqInterface_t *pCmdqIFOld = g_tIspMidHandler.pCurMhalCmdQ;
            MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler.pLocalMhalCmdQ;
            int s32LastBufIndex = g_tIspMidHandler.u32CmdQBufWritePtr;
            u16 u16CurFence;

            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIF;
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_MODE);
            DrvIsp_ClrCmdqIrq(hIsp, 1);
            CameraIspAddCmdqWaitEventCmd(pCmdqIF, E_ISP_CMDQ_IRQ_IDLE);
            DrvIsp_ClrCmdqIrq(hIsp, 1);
            DrvIsp_MaskCmdqIrq(hIsp, 4, 0);
            pCmdqIF->MHAL_CMDQ_WriteRegCmdqMaskMulti(pCmdqIF, (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[s32LastBufIndex]), g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex]);
            gu16CmdIspIdleFenceId++;
            DrvIsp_SetDebugFenceID(hIsp, 2, gu16CmdIspIdleFenceId);
            pCmdqIF->MHAL_CMDQ_KickOffCmdq(pCmdqIF);
            u16CurFence = DrvIsp_GetDebugFenceID(hIsp, 2);
            CameraIspChangeCmdqIfCallBack(E_ISP_CMDQIF_CB_CMDQ_BUF_MODE);
            g_tIspMidHandler.pCurMhalCmdQ = pCmdqIFOld;
            g_tIspMidHandler.bCmdQBufdirty[s32LastBufIndex] = 0;
            ISPMID_INFO("[ISP][%d]WrSize = %d, F0: (%u , %u), diff=%u\n", s32LastBufIndex, g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex], gu16CmdIspIdleFenceId, u16CurFence, gu16CmdIspIdleFenceId - u16CurFence);
            u32WrSize = g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex];
            g_tIspMidHandler.u32CmdQBufMaxWrSize = u32WrSize < g_tIspMidHandler.u32CmdQBufMaxWrSize ? g_tIspMidHandler.u32CmdQBufMaxWrSize : u32WrSize;
            g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32LastBufIndex] = 0;
        }
        else
        {
            g_tIspMidHandler.bCmdQBufdirty[g_tIspMidHandler.u32CmdQBufWritePtr] = 1;
            g_tIspMidHandler.bCmdQBufdirty[(g_tIspMidHandler.u32CmdQBufWritePtr + 1) & 1] = 0;
            ISPMID_INFO("Dirty->[%d]\n", g_tIspMidHandler.u32CmdQBufWritePtr);
            u32WrSize = g_tIspMidHandler.u32RefCmdQWriteBufIndex[g_tIspMidHandler.u32CmdQBufWritePtr];
            g_tIspMidHandler.u32CmdQBufMaxWrSize = u32WrSize < g_tIspMidHandler.u32CmdQBufMaxWrSize ? g_tIspMidHandler.u32CmdQBufMaxWrSize : u32WrSize;
        }
    }
    else
    {
        MHAL_CMDQ_CmdqInterface_t *pCmdqIF = g_tIspMidHandler.pCurMhalCmdQ;
        int s32BufIndex = g_tIspMidHandler.u32CmdQBufWritePtr;

        pCmdqIF->MHAL_CMDQ_WriteRegCmdqMaskMulti(pCmdqIF, (MHAL_CMDQ_MultiCmdBufMask_t *)BufGetVirtAddr(g_tIspMidHandler.hRefCmdQBufHandler[s32BufIndex]), g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32BufIndex]);
        g_tIspMidHandler.bCmdQBufdirty[s32BufIndex] = 0;
        u32WrSize = g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32BufIndex];
        g_tIspMidHandler.u32CmdQBufMaxWrSize = u32WrSize < g_tIspMidHandler.u32CmdQBufMaxWrSize ? g_tIspMidHandler.u32CmdQBufMaxWrSize : u32WrSize;
        g_tIspMidHandler.u32RefCmdQWriteBufIndex[s32BufIndex] = 0;
    }
    return nRet;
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
    if (g_Ispmid_globallock_Inited != 0)
    {
        CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
        return;
    }
}

void CameraOS_MutexUnlock(void)
{
    if (g_Ispmid_globallock_Inited != 0)
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return;
    }
}

void IspMidEarlyInit(void)
{
    ISP_DRV_HANDLE handle;
    u32 uVar1;

    __memzero(&g_tIspMidHandler,0xf4);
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
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("DRAM Info:  Size %d    Type %d    Bus %d\n",g_ChipInfo.tDramInfo.nBytes, (u32)g_ChipInfo.tDramInfo.nType,(u32)g_ChipInfo.tDramInfo.nBusWidth);
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("Chip ID: 0x%X    Revision: 0x%X\n",g_ChipInfo.u32ChipId,g_ChipInfo.u32ChipRevision) ;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("Resolution ID: 0x%X\n",(u32)g_ChipInfo.u16ResolutionId);
        return;
    }
}

void CameraFinalRelease(void)
{
    CamOsMutexDestroy(&g_tIspMidHandler.tGlobalLock);
    g_Ispmid_globallock_Inited = 0;
}

int CameraDebugShowInfo(unsigned int nCh, char *sBuf, unsigned int nMaxLen)
{
    u64 a20;
    int bVar1;
    u16 uVar2;
    u32 uVar3;
    u32 uVar4;
    ISP_DRV_HANDLE handle;
    IspMidChData_t *pIVar5;
    u32 a4;
    u32 a5;
    IspInOutMode_e a6;
    IspHDRType_e a7;
    u32 a8;
    IspRotationType_e a9;
    ISP_DATAPRECISION a10;
    SEN_BAYER a11;
    SEN_RGBIR a12;
    u32 a14;
    u32 a15;
    u32 a16;
    u32 a17;
    u32 a18;
    int iVar6;
    IspMidChData_t **ppIVar7;
    int a3;
    u32 a19;
    BufHandle *ppvVar8;

    uVar3 = CameraIsp_ChDataOpenedCounter();
    if (uVar3 - 1 < 4)
    {
        ppIVar7 = (IspMidChData_t **)&g_tIspMidHandler.u32CmdQWriteBufIndex;
        bVar1 = CamOsSnprintf(sBuf,nMaxLen,"Build Info\t: [%s] [%s]\n","Oct 22 2020","14:58:41");
        uVar4 = (u32)bVar1;
        bVar1 = CamOsSnprintf(sBuf + uVar4,nMaxLen - uVar4,"ChipRev: %d, Bus: %d, ResId: %d\n", g_ChipInfo.u32ChipRevision,(u32)g_ChipInfo.tDramInfo.nBusWidth, (u32)g_ChipInfo.u16ResolutionId);
        a3 = 0;
        iVar6 = uVar4 + bVar1;
        bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6,"Total ISP process channel num : %d\n",uVar3) ;
        iVar6 = iVar6 + (u32)bVar1;
        bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6, " =============================================================================================================\n" );
        iVar6 = iVar6 + (u32)bVar1;
        bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6, "  Ch  InW  InH Mod HDR 3DNR Rot Fmt BayID RGBIR SnrID ShDly GnDly ShDiff GnDiff CtrlFlag Cus3A  nFrmCnt MaxUse\n" );
        iVar6 = iVar6 + (u32)bVar1;
        bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6, " -------------------------------------------------------------------------------------------------------------\n" );
        iVar6 = iVar6 + (u32)bVar1;
        do
        {
            ppIVar7 = ppIVar7 + 1;
            pIVar5 = *ppIVar7;
            if ((pIVar5 != NULL) && (pIVar5->bChEnabled != 0))
            {
                a4 = (pIVar5->tIspAttr).tCrop.w;
                a5 = (pIVar5->tIspAttr).tCrop.h;
                a6 = (pIVar5->tIspAttr).eMode;
                a7 = (pIVar5->tIspAttr).eHdrType;
                a8 = pIVar5->n3DnrLevel;
                uVar3 = pIVar5->nSensorID;
                a9 = (pIVar5->tIspAttr).eIspRotType;
                a10 = (pIVar5->tIspAttr).eIspDataPrecision;
                a11 = (pIVar5->tIspAttr).eSnrBayerID;
                a12 = (pIVar5->tIspAttr).eSnrRgbIrId;
                a14 = (pIVar5->tSrInfo).nAEShutterDelay;
                a15 = (pIVar5->tSrInfo).nAEGainDelay;
                a16 = (pIVar5->tIsp_3A_FrameCnt).uShutterFrmCntDiff;
                a17 = (pIVar5->tIsp_3A_FrameCnt).uGainFrmCntDiff;
                a19 = pIVar5->nFlagCus3A;
                a18 = pIVar5->nCtrlFlag;
                a20 = pIVar5->nFrameCount;
                uVar4 = BufPoolGetMaxUsed(pIVar5->hHwStatisticsBufPoolHandler);
                bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6, "  %2d %4d %4d   %d   %d    %d   %d  %2d     %d     %d 0x%03x     %d     %d      %d      %d     0x%02x  0x%02x %8lld      %d\n" ,a3,a4,a5,a6,a7,a8,a9,a10,a11,a12,uVar3 & 0xfff,a14,a15,a16,a17,a18, a19,a20,uVar4);
                iVar6 = iVar6 + (u32)bVar1;
            }
            a3 = a3 + 1;
        } while (a3 != 4);
        bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6, " =============================================================================================================\n" );
        iVar6 = iVar6 + (u32)bVar1;
        bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6,"MaxCmdQWr\t: %d\n", g_tIspMidHandler.u32CmdQBufMaxWrSize);
        iVar6 = iVar6 + (u32)bVar1;
        if (g_tIspMidHandler.pChData[0] != NULL)
        {
            if ((g_tIspMidHandler.pChData[0]->tIspAttr).bIsFrameMode == 0)
            {
                uVar3 = (u32)gu16CmdIspIdleFenceId;
                handle = DrvIsp_GetHandle();
                uVar2 = DrvIsp_GetDebugFenceID(handle,2);
                bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6,"ISP Fence(Done)\t: %u(%u)\n",uVar3, (u32)uVar2);
                iVar6 = iVar6 + (u32)bVar1;
                if ((int)(g_nIspSkipFuncFlag << 0x1c) < 0)
                {
                    ppvVar8 = (BufHandle *)&g_tIspMidHandler.u32CmdQBufWritePtr;
                    do
                    {
                        ppvVar8 = ppvVar8 + 1;
                        uVar4 = 0;
                        uVar3 = BufGetVirtAddr(*ppvVar8);
                        do
                        {
                            bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6,"CmdQBuf\t: %u 0x%x, %d\n",uVar4, *(u32 *)(uVar3 + uVar4 * 8), (u32)*(u16 *)(uVar3 + uVar4 * 8 + 4));
                            uVar4 = uVar4 + 1;
                            iVar6 = iVar6 + (u32)bVar1;
                        } while (uVar4 != 0x32);
                    } while (ppvVar8 != g_tIspMidHandler.hRefCmdQBufHandler + 1);
                }
            }
            bVar1 = CamOsSnprintf(sBuf + iVar6,nMaxLen - iVar6,"AWB\t\t: R=%u, GR=%u, GB=%u, B=%u \n", (g_tIspMidHandler.pChData[0]->tDbgInfo).nAwbR, (g_tIspMidHandler.pChData[0]->tDbgInfo).nAwbGR, (g_tIspMidHandler.pChData[0]->tDbgInfo).nAwbGB, (g_tIspMidHandler.pChData[0]->tDbgInfo).nAwbB);
            iVar6 = iVar6 + (u32)bVar1;
        }
        sBuf[iVar6] = 0;
    }
    else
    {
        iVar6 = 0;
    }
    return iVar6;
}

void CameraDebugSetSensorFPS(int nCh, unsigned int nFps)
{
    if (-1 < (int)(g_nIspSkipFuncFlag << 0x1f))
    {
        DrvSensorSetFPS(nCh,nFps);
        DrvSensorAeNotify(nCh,SENSOR_FRAME_ACTIVE);
        return;
    }
}

MLOAD_HANDLE CameraDebugGetMloadHandle(void)
{
    return g_tIspMidHandler.pChData[0]->hMload;
}

void CameraDebugSetControlFlag(int nCh, unsigned int nItem, unsigned char bEn)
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

unsigned int CameraIsp_GetVifChBySensorId(unsigned int nSensorId)
{
    u32 u32SensorExist = g_nIspSkipFuncFlag & 0x1;

    if (u32SensorExist == 0)
    {
        u8 nDevID = 0;
        u8 nVifCh = 0;

        if (nSensorId < 4)
        {
            DrvVif_SNRPad2DevID(nSensorId, &nDevID, NULL);
            DrvVif_Dev2ChnID(nDevID, &nVifCh);
            return nVifCh;
        }
        return -1;
    }
    return 0;
}

inline unsigned int CameraIsp_GetVifHdrChOffset(void)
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
    int nRet = 0;
    u32 nLimitWidth = 0;

    if (pOpenAttr->nSerialCh >= 5)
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
    MS_BOOL MVar1;
    u8 bVar2;
    u8 uVar3;
    u16 uVar4;
    ISP_DRV_HANDLE handle;
    int iVar5;
    u32 uVar6;
    u32 uVar7;
    char *pcVar8;
    u32 uVar9;
    ISP_DRV_HANDLE handle_00;
    u32 uVar10;
    int (*p_Var11)();
    CameraMemAlloctor_t *pCVar12;
    CameraMemAlloctor_t *pCVar13;
    CameraMemAlloctor_t *pCVar14;
    void **pp_Var15;
    unsigned long uVar16;
    IspMidChData_t *pChData;
    IspInOutAttr_t *ptIspAttr;
    u16 Bgain;
    CameraMode_e eMode;
    u16 uVar17;
    u32 local_1f4;
    u32 local_1f0;
    u32 local_1ec;
    u32 local_1e8;
    u32 local_1e4;
    SensorShutterInfo_t tSnrShutterInfo;
    IspInOutAttr_t tIspAttr;

    local_1f4 = 0;
    local_1f0 = 0;
    tSnrShutterInfo.length = 0;
    tSnrShutterInfo.max = 0x13de4355;
    tSnrShutterInfo.min = 0x775c;
    tSnrShutterInfo.step = 0x775c;
    handle = DrvIsp_GetHandle();
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    if (pOpenAttr != NULL)
    {
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        CameraChangeMhalCmdqIF(NULL,0);
        CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
        MVar1 = DrvIsp_CheckChipCapability(pOpenAttr->nCropWidth,pOpenAttr->nCropHeight);
        if (MVar1 == 1)
        {
            if ((handle != (ISP_DRV_HANDLE)0x0) && (iVar5 = CameraIsp_CheckOpenAttrParamValid(pOpenAttr), iVar5 == 0))
            {
                uVar6 = CameraIsp_ChDataOpenedCounter();
                pChData = g_tIspMidHandler.pChData[pOpenAttr->nSerialCh];
                if (pChData == NULL)
                {
                    pChData = CamOsMemAlloc(0x18390);
                    if (pChData != NULL)
                    {
                        __memzero(pChData,0x18390);
                        pChData->nSensorID = pOpenAttr->nSensorID;
                        g_tIspMidHandler.pChData[pOpenAttr->nSerialCh] = pChData;
                        uVar7 = IspLogGetEn();
                        if ((int)(uVar7 << 0x1c) < 0)
                        {
                            CamOsPrintf("ChData Size = %d",0x18390);
                        }
                        goto LAB_0003bb8a;
                    }
                    uVar6 = IspLogGetEn();
                    if ((int)(uVar6 << 0x1f) < 0)
                    {
                        CamOsPrintf("\0013MhalCameraOpen allocate ISP channel data failed\n");
                    }
                }
                else
                {
                    if (pChData->nSensorID != pOpenAttr->nSensorID)
                    {
                        uVar7 = IspLogGetEn();
                        if ((uVar7 & 1) == 0)
                        {
                            uVar7 = 0;
                        }
                        else
                        {
                            CamOsPrintf("\0013incompatible ID ch:%u snr:%u neq snr:%u\n",pOpenAttr->nSerialCh, pOpenAttr->nSensorID,pChData->nSensorID);
                            uVar7 = 0;
                        }
                        goto LAB_0003c4a0;
                    }
LAB_0003bb8a:
                    uVar7 = CameraIsp_GetVifChBySensorId(pChData->nSensorID);
                    iVar5 = DrvSensorExist(pChData->nSensorID);
                    if (iVar5 == 0)
                    {
                        iVar5 = DrvSensorGetPlaneInfoByChn(uVar7,&pChData->tSrInfo);
                        if (((iVar5 == 0) && (iVar5 = DrvSensorGetShutterInfo(uVar7,&tSnrShutterInfo), iVar5 == 0)) && (iVar5 = DrvSensorGetAEMinMaxGain(uVar7,&local_1f4,&local_1f0), iVar5 == 0)) goto LAB_0003bbf6;
                        uVar10 = IspLogGetEn();
                        if ((int)(uVar10 << 0x1f) < 0)
                        {
                            CamOsPrintf("\n!!!!!!!!!!!~~~~~~~~~~~~~~~~~~~ERROR!!!");
                        }
                        uVar10 = IspLogGetEn();
                        if (-1 < (int)(uVar10 << 0x1f)) goto LAB_0003c4a0;
                        pcVar8 = "%s, line:%d DrvSensorGetXXX error!\n";
                        iVar5 = 0x289a;
                        goto override_prt_3bed8_6c36b0c3;
                    }
                    __memzero(&pChData->tSrInfo,0x74);
LAB_0003bbf6:
                    if ((int)(g_nIspSkipFuncFlag << 0x1d) < 0)
                    {
                        pOpenAttr->u8ForceIspSclAckEnable = 1;
                    }
                    uVar10 = IspLogGetEn();
                    if ((int)(uVar10 << 0x1f) < 0)
                    {
                        uVar10 = DrvIsp_Vif_GetInputMask(handle);
                        CamOsPrintf("\n===== [%s] begin ===== VifMask : %x\n",__FUNCTION__,uVar10);
                    }
                    uVar10 = IspLogGetEn();
                    if ((int)(uVar10 << 0x1f) < 0)
                    {
                        CamOsPrintf("Ch= %d, SNR ID: 0x%x, VifCh = 0x%x, PreOpen = %d\n",pOpenAttr->nSerialCh, pOpenAttr->nSensorID,uVar7,uVar6);
                    }
                    uVar10 = IspLogGetEn();
                    if ((int)(uVar10 << 0x1f) < 0)
                    {
                        CamOsPrintf("3DNR = %d, Rotation = %d, AckTie : %d\n",pOpenAttr->n3DNRLevel, pOpenAttr->eRotationType,(u32)pOpenAttr->u8ForceIspSclAckEnable);
                    }
                    uVar10 = IspLogGetEn();
                    if ((int)(uVar10 << 0x1f) < 0)
                    {
                        CamOsPrintf("(W, H): (%d, %d)\n",pOpenAttr->nCropWidth,pOpenAttr->nCropHeight);
                    }
                    uVar10 = IspLogGetEn();
                    if ((int)(uVar10 << 0x1f) < 0)
                    {
                        CamOsPrintf("PixelFmt: %d, BayerID: %d, YuvOrder: %d\n",pOpenAttr->ePixelFmt, pOpenAttr->eBayerID,pOpenAttr->eYuvOrder);
                    }
                    uVar10 = IspLogGetEn();
                    if ((int)(uVar10 << 0x1f) < 0)
                    {
                        CamOsPrintf("Mode: %d, HdrType: %d\n",pOpenAttr->eMode,pOpenAttr->eHdrType);
                    }
                    if (pChData->bChEnabled == 0)
                    {
                        iVar5 = CameraIsp_WorkQueueInit(pChData,uVar6);
                        if (iVar5 != 0)
                        {
                            uVar10 = IspLogGetEn();
                            if (-1 < (int)(uVar10 << 0x1e)) goto LAB_0003c4a0;
                            pcVar8 = "%s, line:%d CameraIsp_WorkQueueInit error!\n";
                            iVar5 = 0x28e8;
                            goto override_prt_3bed8_6c36b0c3;
                        }
                        pCVar13 = pOpenAttr->ptMemAlloc;
                        if (pCVar13 != NULL)
                        {
                            pCVar12 = &g_tIspMidHandler.tMemAlloc;
                            pCVar14 = pCVar13;
                            do
                            {
                                pp_Var15 = &pCVar14->map;
                                p_Var11 = pCVar14->free;
                                pCVar12->alloc = pCVar14->alloc;
                                pCVar12->free = p_Var11;
                                pCVar12 = (CameraMemAlloctor_t *)&pCVar12->map;
                                pCVar14 = (CameraMemAlloctor_t *)pp_Var15;
                            } while (pp_Var15 != (void **)&pCVar13->flush_cache);
                            *(void **)pCVar12 = *pp_Var15;
                        }
                        uVar4 = DrvIsp_GetDebugFenceID(handle,7);
                        DrvIsp_SetDebugFenceID(handle,7,(u16)(1 << (pOpenAttr->nSerialCh & 0xff)) | uVar4);
                    }
                    else
                    {
                        uVar10 = IspLogGetEn();
                        if ((int)(uVar10 << 0x1f) < 0)
                        {
                            CamOsPrintf("=== Reopen ch[%d] ===\n",pOpenAttr->nSerialCh);
                        }
                        uVar10 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                        if (uVar10 == 0)
                        {
                            CameraIsp_UnRegisterCallbackAPI(pChData);
                            uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                            if (uVar3 == 0)
                            {
                                CameraIspCmdqBuffer_CleanCmdq();
                                CameraIspCmdqBuffer_DeInit(pChData);
                                uVar10 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                                CameraIsp_HdrPipeDeInit(uVar10,pChData);
                            }
                            if (uVar6 == 1)
                            {
                                uVar10 = 0;
                            }
                            else
                            {
                                uVar10 = 0xff;
                            }
                            CameraIsp_WorkQueueFlush(pChData,uVar10);
                        }
                    }
                    CameraIsp_EnableIspRegShadow(pOpenAttr->eMode,0,0);
                    if ((u32)(pOpenAttr->ePixelFmt + ~eCameraPixelFormat_Bayer16BPP) < 2)
                    {
                        pOpenAttr->n3DNRLevel = 0;
                        CameraIsp_InitChannelFmt(pOpenAttr,pChData);
                        CameraIsp_InitIspAttribute(pOpenAttr,pChData,&tIspAttr);
                        uVar10 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                        if (uVar10 == 0)
                        {
                            bVar2 = IspMid_IsFrameMode(pOpenAttr->eMode);
                            DrvIsp_SetDebugFenceID(handle,6,(u16)bVar2);
                            CameraIsp_RegisterCallbackAPI(pChData);
                        }
                        if (uVar6 == 0)
                        {
                            uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                            DrvIsp_PowerOn(handle,uVar3);
                        }
                        uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                        if (uVar3 == 0)
                        {
                            DrvIsp_ApplyIspBypassMode(handle);
                            DrvIsp_InOutModeConfig(handle,(IspInOutAttr_t *)&pChData->tIspAttr);
                            uVar10 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                            CameraIsp_HdrPipeInit(uVar10,pOpenAttr,pChData,&pChData->tIspAttr);
                        }
                        uVar10 = IspLogGetEn();
                        if ((int)(uVar10 << 0x1c) < 0)
                        {
                            CamOsPrintf("nFlagCus3A = 0x%x\n",g_tIspMidHandler.nFlagCus3A[pOpenAttr->nSerialCh]);
                        }
                        pChData->nFlagCus3A = 0;
                        g_tIspMidHandler.nCurSerialCh = pOpenAttr->nSerialCh;
                        pChData->bChEnabled = 1;
                        uVar10 = IspLogGetEn();
                        if ((uVar10 & 1) != 0)
                        {
                            CamOsPrintf("[%s] ISP bypass mode\n",__FUNCTION__);
                        }
LAB_0003c520:
                        iVar5 = 0;
                    }
                    else
                    {
                        bVar2 = IspMid_IsFrameMode(pOpenAttr->eMode);
                        DrvIsp_SetDebugFenceID(handle,6,(u16)bVar2);
                        if (pChData->bChEnabled != 0)
                        {
                            Camera3DNR_DeInit(pChData);
                            Camera3DNR_ReleaseBuffer(pChData);
                            CameraIsp_EnableChannel3A(pOpenAttr->nSerialCh,NULL);
                            uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                            if (uVar3 == 0)
                            {
                                DrvIsp_PowerOff(handle,0);
                                CameraIspAlgo_3A_StatisticDeInit();
                                CameraIspAlgo_WDR_DeInit(pChData);
                                DrvIsp_ExtWdmaActDisable(handle,ISP_WDMA_ISP_OUT,1);
                                CameraIspAlgo_WDR_ReleaseBuffer(pChData);
                                uVar10 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                                CameraIsp_HdrPipeReleaseBuffer(uVar10,pChData);
                            }
                            CameraIspAlgo_DoHdrLinearAeConversion (uVar7,pOpenAttr->eMode,pChData,&tSnrShutterInfo,local_1f4,local_1f0);
                            AeInitParamConversion((pChData->tAe).hAe,&(pChData->tAe).tAeInitParam);
                            DrvAlgo_IF_IQ_ForceTrigIQ(pChData->tIq[pChData->ntIq_active_index].hIq,IQ_PA_ALL,0);
                        }
                        CameraIsp_InitChannelFmt(pOpenAttr,pChData);
                        CameraIsp_InitIspAttribute(pOpenAttr,pChData,&tIspAttr);
                        uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                        if (uVar3 == 1)
                        {
                            uVar10 = g_Cus3ABypassMode & 2;
                        }
                        else
                        {
                            uVar10 = g_Cus3ABypassMode & 1;
                        }
                        if (uVar10 == 0)
                        {
                            pChData->nFlagCus3A = g_tIspMidHandler.nFlagCus3A[pOpenAttr->nSerialCh];
                        }
                        CameraIsp_3A_FrameCntInit(pChData,pOpenAttr->nSerialCh);
                        uVar10 = IspLogGetEn();
                        if ((int)(uVar10 << 0x1c) < 0)
                        {
                            CamOsPrintf("ShutDelay= %d, GainDelay= %d\n",(pChData->tSrInfo).nAEShutterDelay, (pChData->tSrInfo).nAEGainDelay);
                        }
                        uVar10 = IspLogGetEn();
                        if ((uVar10 & 8) != 0)
                        {
                            CamOsPrintf("nFlagCus3A = 0x%x\n",pChData->nFlagCus3A);
                        }
                        uVar10 = IspLogGetEn();
                        if ((int)(uVar10 << 0x1c) < 0)
                        {
                            CamOsPrintf("nCtrlFlag = 0x%x\n",pChData->nCtrlFlag);
                        }
                        if (pChData->bChEnabled == 0)
                        {
                            iVar5 = CameraIsp_StatisticsAllocateBuffer(pOpenAttr,pChData);
                            if (iVar5 == 0)
                            {
                                iVar5 = CameraMload_Init(pOpenAttr,pChData);
                                if (iVar5 == 0)
                                {
                                    uVar10 = pChData->nSensorID;
                                    if (3 < uVar10)
                                    {
                                        uVar10 = 0;
                                    }
                                    iVar5 = CameraIspAlgo_LoadIQFile(uVar10,&pChData->sIspCfgDbgHnd);
                                    if (iVar5 != 0)
                                    {
                                        pChData->nCtrlFlag = 0;
                                        uVar10 = pChData->ntIq_active_index;
                                        pChData->tIq[uVar10].tIqOutput.tIsp.Shd.wbg.r_gain = 0x400;
                                        pChData->tIq[uVar10].tIqOutput.tIsp.Shd.wbg.gr_gain = 0x400;
                                        pChData->tIq[uVar10].tIqOutput.tIsp.Shd.wbg.gb_gain = 0x400;
                                        pChData->tIq[uVar10].tIqOutput.tIsp.Shd.wbg.b_gain = 0x400;
                                        pChData->tIq[uVar10].tIqOutput.tIsp.Shd.isp_gain_p0 = 0x400;
                                        pChData->tIq[uVar10].tIqOutput.tIsp.Shd.isp_gain_p1 = 0x400;
                                        pChData->tIq[uVar10].tIqOutput.tIsp.Shd.isp_gain_post = 0x400;
                                        (pChData->tAe).tAeOutput.SensorGain = 0xc00;
                                        (pChData->tAe).tAeOutput.SensorGainHDR = 0xc00;
                                        (pChData->tAe).tAeOutput.Shutter = 5000;
                                        (pChData->tAe).tAeOutput.IspGain = 0x400;
                                        (pChData->tAe).tAeOutput.ShutterHDR = 500;
                                        (pChData->tAe).tAeOutput.IspGainHDR = 0x400;
                                        (pChData->tAwb).tAwbOutput.tGain.nRgain = 0x400;
                                        (pChData->tAwb).tAwbOutput.tGain.nGrgain = 0x400;
                                        (pChData->tAwb).tAwbOutput.tGain.nGbgain = 0x400;
                                        (pChData->tAwb).tAwbOutput.tGain.nBgain = 0x400;
                                        uVar10 = IspLogGetEn();
                                        if ((int)(uVar10 << 0x1e) < 0)
                                        {
                                            CamOsPrintf("\nCameraIspAlgo_LoadIQFile FAIL !!!!!! Line: %d",0x29a9);
                                        }
                                        goto LAB_0003c074;
                                    }
                                    if ((pOpenAttr->tIspSnrEarlyInitParam).u32Size == 0)
                                    {
LAB_0003c00c:
                                        Bgain = 0x400;
                                        uVar17 = 0x400;
                                        uVar4 = 0x400;
                                    }
                                    else
                                    {
                                        uVar16 = (pOpenAttr->tIspSnrEarlyInitParam).u32Revision;
                                        if (uVar16 == 0)
                                        {
                                            uVar4 = (pOpenAttr->tIspSnrEarlyInitParam).u.tMasSnrEarlyInitParam. u16SnrEarlyAwbRGain;
                                            uVar17 = (pOpenAttr->tIspSnrEarlyInitParam).u.tMasSnrEarlyInitParam. u16SnrEarlyAwbGGain;
                                            Bgain = (pOpenAttr->tIspSnrEarlyInitParam).u.tMasSnrEarlyInitParam. u16SnrEarlyAwbBGain;
                                        }
                                        else
                                        {
                                            if (uVar16 != 1) goto LAB_0003c00c;
                                            uVar4 = (pOpenAttr->tIspSnrEarlyInitParam).u.tCusSnrEarlyInitParam. u16SnrEarlyAwbRGain;
                                            uVar17 = (pOpenAttr->tIspSnrEarlyInitParam).u.tCusSnrEarlyInitParam. u16SnrEarlyAwbGGain;
                                            Bgain = (pOpenAttr->tIspSnrEarlyInitParam).u.tMasSnrEarlyInitParam. u16SnrEarlyAwbRGain;
                                        }
                                    }
                                    uVar3 = IspMid_IsRGBIRType((pChData->tIspAttr).eSnrRgbIrId);
                                    if (uVar3 == 0)
                                    {
                                        uVar10 = 0x3ffff;
                                    }
                                    else
                                    {
                                        uVar10 = 0x3fff;
                                    }
                                    CameraIspAlgo_3A_IQ_Init (pChData,pOpenAttr->nSerialCh,&tSnrShutterInfo,local_1f4,local_1f0, uVar10,tIspAttr.u16IQWidth,tIspAttr.u16IQHeight,uVar4,uVar17,Bgain);
                                    IspmidAlgoEvent(pOpenAttr->nSerialCh,E_ALGO_TYPE_AE,1);
                                    IspmidAlgoEvent(pOpenAttr->nSerialCh,E_ALGO_TYPE_AWB,1);
                                    IspmidAlgoEvent(pOpenAttr->nSerialCh,E_ALGO_TYPE_AF,1);
                                    goto LAB_0003c074;
                                }
                                uVar10 = IspLogGetEn();
                                if ((int)(uVar10 << 0x1f) < 0)
                                {
                                    pcVar8 = "%s, line:%d CameraMload_Init error!\n";
                                    iVar5 = 0x2982;
                                    goto override_prt_3bed8_6c36b0c3;
                                }
                            }
                            else
                            {
                                uVar10 = IspLogGetEn();
                                if ((int)(uVar10 << 0x1f) < 0)
                                {
                                    pcVar8 = "%s, line:%d CameraIsp_StatisticsAllocateBuffer error!\n";
                                    iVar5 = 0x297a;
                                    override_prt_3bed8_6c36b0c3: CamOsPrintf(pcVar8,__FUNCTION__,iVar5);
                                }
                            }
                        }
                        else
                        {
LAB_0003c074:
                            uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                            if ((uVar3 == 0) || ((uVar3 == 1 && (pChData->bChEnabled == 0))))
                            {
                                uVar4 = (pChData->tIspAttr).u16IQWidth;
                                uVar17 = (pChData->tIspAttr).u16IQHeight;
                                local_1ec = 0;
                                local_1e8 = 0;
                                local_1e4 = 0;
                                uVar10 = IspMLoadGetWdrSize();
                                __memzero(&pChData->tIspWdrBuf,0x1c);
                                iVar5 = CameraAllocDmaBuffer (pOpenAttr->ptMemAlloc,"ISP_WDR",uVar10,&local_1ec,&local_1e8, &local_1e4,1);
                                if (iVar5 == -1)
                                {
                                    uVar9 = IspLogGetEn();
                                    if ((int)(uVar9 << 0x1e) < 0)
                                    {
                                        CamOsPrintf("Failed to allocate physical memory, req size = 0x%X\n",uVar10);
                                    }
                                    uVar10 = IspLogGetEn();
                                    if ((int)(uVar10 << 0x1f) < 0)
                                    {
                                        pcVar8 = "%s, line:%d CameraIspAlgo_WDR_AllocateBuffer error!\n";
                                        iVar5 = 0x29f8;
                                        goto override_prt_3bed8_6c36b0c3;
                                    }
                                    goto LAB_0003c4a0;
                                }
                                (pChData->tIspWdrBuf).nPitch = 0;
                                (pChData->tIspWdrBuf).nVirt = local_1e8;
                                (pChData->tIspWdrBuf).nPhysAddr = local_1ec;
                                (pChData->tIspWdrBuf).nMiuAddr = local_1e4;
                                (pChData->tIspWdrBuf).nBufSize = uVar10;
                                (pChData->tIspWdrBuf).nWidth = (u32)uVar4;
                                (pChData->tIspWdrBuf).nHeight = (u32)uVar17;
                            }
                            uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                            if ((uVar3 == 0) || (uVar6 == 0))
                            {
                                uVar4 = (pChData->tIspAttr).u16IQWidth;
                                uVar17 = (pChData->tIspAttr).u16IQHeight;
                                handle_00 = DrvIsp_GetHandle();
                                if (handle_00 == (ISP_DRV_HANDLE)0x0)
                                {
                                    uVar10 = IspLogGetEn();
                                    if ((int)(uVar10 << 0x1e) < 0)
                                    {
                                        pcVar8 = "%s ch data:NULL\n";
LAB_0003c172:
                                        CamOsPrintf(pcVar8,"CameraIspAlgo_WDR_Init");
                                    }
                                }
                                else if (((pChData->tIspWdrBuf).nPhysAddr == 0) || (uVar10 = (pChData->tIspWdrBuf).nMiuAddr, uVar10 == 0))
                                {
                                    uVar10 = IspLogGetEn();
                                    if ((int)(uVar10 << 0x1e) < 0)
                                    {
                                        pcVar8 = "%s Addr is NULL.\n";
                                        goto LAB_0003c172;
                                    }
                                }
                                else
                                {
                                    uVar9 = GetMiuSelBoundry();
                                    DrvIsp_Statistics1MiuSel(handle_00,(u16)(uVar9 <= uVar10));
                                    DrvIsp_WDRSetWdrMloadBuffer (handle_00,(pChData->tIspWdrBuf).nMiuAddr + 0xf & 0x7ffffff0);
                                    DrvIsp_WDRSetWdrLocalSizeEX(handle_00,uVar4,uVar17,3,3);
                                    uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                                    DrvIsp_WDRMultipleFrameEnable(handle_00,uVar3 == 1);
                                }
                            }
                            uVar10 = pChData->n3DnrLevel;
                            ptIspAttr = &pChData->tIspAttr;
                            iVar5 = Camera3DNR_AllocateBuffer (pChData,&pChData->stDnrAttr,ptIspAttr,pOpenAttr->ptMemAlloc,uVar10) ;
                            if (iVar5 == 0)
                            {
                                uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                                if (uVar3 == 0)
                                {
                                    CameraIspAlgo_3A_IQ_Config(pOpenAttr->nSerialCh,pChData,ptIspAttr);
                                    DrvIsp_ConfigIspPipeSrcMux(handle);
                                    DrvIsp_InOutModeConfig(handle,(IspInOutAttr_t *)ptIspAttr);
                                    uVar9 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                                    iVar5 = CameraIsp_HdrPipeAllocateBuffer(uVar9,pOpenAttr,pChData,ptIspAttr);
                                    if (iVar5 != 0)
                                    {
                                        uVar10 = IspLogGetEn();
                                        if ((int)(uVar10 << 0x1e) < 0)
                                        {
                                            pcVar8 = "[%s] line: %d CameraIsp_HdrPipeAllocateBuffer Error!!!!!\n";
                                            iVar5 = 0x2a20;
                                            goto override_prt_3bed8_6c36b0c3;
                                        }
                                        goto LAB_0003c4a0;
                                    }
                                    uVar9 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                                    CameraIsp_HdrPipeInit(uVar9,pOpenAttr,pChData,ptIspAttr);
                                }
                                CameraIsp_RegisterCallbackAPI(pChData);
                                uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                                if ((uVar3 == 0) || (uVar6 == 0))
                                {
                                    DrvIsp_PowerOn(handle,uVar3);
                                }
                                g_tIspMidHandler.nCurSerialCh = pOpenAttr->nSerialCh;
                                pChData->bChEnabled = 1;
                                CameraIspAlgo_DoIq(pChData,NULL);
                                memcpy(pChData->tIqShdPerFrame + pChData->ntIqPerFrame_active_index, &pChData->tIq[pChData->ntIq_active_index].tIqOutput.tIsp.ShdPerFrame,0x400);
                                CameraIspAlgo_RefreshIqGainData(pChData);
                                uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                                if (uVar3 == 0)
                                {
                                    _CameraIsp_ApplyIQ(&g_tIspMidHandler, pOpenAttr->nSerialCh, 0, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
                                    _CameraIsp_ApplyIQ(&g_tIspMidHandler, pOpenAttr->nSerialCh, 1, pChData->ntIq_active_index, pChData->ntIqPerFrame_active_index);
                                    DrvIsp_ClrCmdqIrq(handle,0x40);
                                    CameraIsp_AddDGainWorkQueue(pOpenAttr->nSerialCh,pChData,0,0);
                                    IspMidWorkExecute(&pChData->tIspMidWorkQ,0,ISPMID_WORK_PARAM_TYPE_3A,1);
                                }
                                if (((int)(pChData->nCtrlFlag << 0x1b) < 0) && ((pChData->nFlagCus3A & 2) == 0))
                                {
                                    CameraIsp_AddSensorShutterGainWorkQueue(uVar7,pChData,0,0,0);
                                    IspMidWorkExecute(&pChData->tIspMidWorkQ,0,ISPMID_WORK_PARAM_TYPE_SENSOR,1);
                                }
                                uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                                if (uVar3 == 1)
                                {
                                    CameraIsp_AddIqShadowWorkQueue (pOpenAttr->nSerialCh,pChData,1,0,eCameraIqGroup0_FS);
                                    CameraIsp_AddIqShadowWorkQueue (pOpenAttr->nSerialCh,pChData,1,0,eCameraIqGroup0_FE);
                                }
                                if ((uVar6 == 0) || (uVar3 = IspMid_IsFrameMode(pChData->eRunningMode), uVar3 == 0))
                                {
                                    Camera3DNR_Enable(0);
                                    Camera3DNR_SoftwareResetFor1stFrame(0);
                                    Camera3DNR_Init(pChData,&pChData->stDnrAttr,ptIspAttr,pChData->n3DnrLevel);
                                    Camera3DNR_SoftwareResetFor1stFrame(pChData->n3DnrLevel);
                                    Camera3DNR_Enable(pChData->n3DnrLevel);
                                }
                                goto LAB_0003c520;
                            }
                            uVar10 = IspLogGetEn();
                            if ((int)(uVar10 << 0x1e) < 0)
                            {
                                pcVar8 = "[%s] line: %d Camera3DNR_AllocateBuffer Error!!!!!\n";
                                iVar5 = 0x2a08;
                                goto override_prt_3bed8_6c36b0c3;
                            }
                        }
LAB_0003c4a0:
                        iVar5 = -1;
                    }
                    uVar3 = IspMid_IsFrameMode(pChData->eRunningMode);
                    if (uVar3 == 0)
                    {
                        CameraIsp_EnableIspRegShadow(pOpenAttr->eMode,0,1);
                    }
                    eMode = pChData->eRunningMode;
                    uVar3 = IspMid_IsFrameMode(eMode);
                    if (uVar3 == 0)
                    {
                        uVar10 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                        CameraIsp_MaskIspInput(eMode,uVar10,0);
                    }
                    if (iVar5 != -1)
                    {
                        uVar6 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                        if (uVar6 == 0)
                        {
                            CameraIspCmdqBuffer_Init(pOpenAttr,pChData);
                        }
                        iVar5 = 0;
                        goto LAB_0003c538;
                    }
                    uVar7 = CameraIsp_VifCh2IspPipe(uVar7,pChData);
                    CameraIsp_HdrPipeReleaseBuffer(uVar7,pChData);
                    Camera3DNR_ReleaseBuffer(pChData);
                    CameraIspAlgo_WDR_ReleaseBuffer(pChData);
                    CameraMload_DeInit(pChData);
                    CameraIsp_StatisticsReleaseBuffer(pChData);
                    CameraIsp_WorkQueueDeInit(pChData,uVar6);
                    CamOsMemRelease(pChData);
                    g_tIspMidHandler.pChData[pOpenAttr->nSerialCh] = NULL;
                }
            }
        }
        else
        {
            uVar6 = IspLogGetEn();
            if ((int)(uVar6 << 0x1e) < 0)
            {
                CamOsPrintf("[%s] !!! ISP line buffer can only support up to 3072!!! (W,H) = (%d, %d)\n", __FUNCTION__,pOpenAttr->nCropWidth,pOpenAttr->nCropHeight);
            }
        }
    }
    iVar5 = -1;
LAB_0003c538:
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    return iVar5;
}

void MhalCameraClose(unsigned int nSerialCh)
{
    u8 uVar1;
    u16 uVar2;
    ISP_DRV_HANDLE handle;
    u32 uVar3;
    u32 nVifCh;
    u32 uVar4;
    IspMidChData_t *pChData;
    CameraMode_e eMode;

    handle = DrvIsp_GetHandle();
    uVar3 = IspLogGetEn();
    if ((int)(uVar3 << 0x1f) < 0)
    {
        uVar3 = DrvIsp_Vif_GetInputMask(handle);
        CamOsPrintf("\n===== %s begin, ch = %d, VifMask: 0x%x ===== \n",__FUNCTION__,nSerialCh, uVar3);
    }
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    pChData = g_tIspMidHandler.pChData[nSerialCh];
    if (pChData == NULL)
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
        {
            CamOsPrintf("%s channel %u already closed\n",__FUNCTION__,nSerialCh);
        }
        CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
        return;
    }
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    CameraChangeMhalCmdqIF(NULL,0);
    CamOsMutexLock(&g_tIspMidHandler.tGlobalLock);
    if (pChData->bChEnabled == 0) goto LAB_0003c71e;
    IspmidAlgoEvent(nSerialCh,E_ALGO_TYPE_AE,0);
    IspmidAlgoEvent(nSerialCh,E_ALGO_TYPE_AWB,0);
    IspmidAlgoEvent(nSerialCh,E_ALGO_TYPE_AF,0);
    CameraIsp_EnableChannel3A(nSerialCh,NULL);
    pChData->bChEnabled = 0;
    uVar3 = CameraIsp_ChDataOpenedCounter();
    uVar2 = DrvIsp_GetDebugFenceID(handle,7);
    DrvIsp_SetDebugFenceID(handle,7,uVar2 & ~(u16)(1 << (nSerialCh & 0xff)));
    if (uVar3 == 0)
    {
        CameraIsp_UnRegisterCallbackAPI(pChData);
    }
    nVifCh = CameraIsp_GetVifChBySensorId(pChData->nSensorID);
    eMode = pChData->eRunningMode;
    uVar1 = IspMid_IsFrameMode(eMode);
    if (uVar1 == 0)
    {
        uVar4 = CameraIsp_VifCh2IspPipe(nVifCh,pChData);
        CameraIsp_MaskIspInput(eMode,uVar4,1);
        if (uVar3 == 0)
        {
            uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
            if (uVar1 == 0)
            {
                CameraIspCmdqBuffer_CleanCmdq();
            }
LAB_0003c660:
            CameraIspCmdqBuffer_DeInit(pChData);
        }
    }
    else if (uVar3 == 0) goto LAB_0003c660;
    uVar1 = IspMid_IsYUV(eCameraPixelFormat_Invalid,pChData);
    if (uVar1 == 0)
    {
        CameraIsp_WorkQueueFlush(pChData,uVar3);
        CameraIsp_WorkQueueDeInit(pChData,uVar3);
        if (uVar3 == 0)
        {
            uVar4 = CameraIsp_VifCh2IspPipe(nVifCh,pChData);
            CameraIsp_HdrPipeDeInit(uVar4,pChData);
        }
        CameraIsp_EnableIspRegShadow(pChData->eRunningMode,0,0);
        if (uVar3 == 0)
        {
            uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
            DrvIsp_PowerOff(handle,uVar1);
            Camera3DNR_DeInit(pChData);
            CameraIspAlgo_3A_StatisticDeInit();
            CameraIspAlgo_WDR_DeInit(pChData);
        }
        DrvIsp_ExtWdmaActDisable(handle,ISP_WDMA_ISP_OUT,1);
        CameraIspAlgo_WDR_ReleaseBuffer(pChData);
        uVar3 = CameraIsp_VifCh2IspPipe(nVifCh,pChData);
        CameraIsp_HdrPipeReleaseBuffer(uVar3,pChData);
        Camera3DNR_ReleaseBuffer(pChData);
        CameraIspAlgo_3A_IQ_DeInit(pChData);
        uVar3 = pChData->nSensorID;
        if (3 < uVar3)
        {
            uVar3 = 0;
        }
        CameraIspAlgo_UnloadIQFile(uVar3,&pChData->sIspCfgDbgHnd);
        pChData->sIspCfgDbgHnd = (ISP_DBGBUF_HANDLE)0x0;
        CameraMload_DeInit(pChData);
        CameraIsp_StatisticsReleaseBuffer(pChData);
    }
    else if (uVar3 == 0)
    {
        uVar1 = IspMid_IsFrameMode(pChData->eRunningMode);
        DrvIsp_PowerOff(handle,uVar1);
    }
LAB_0003c71e:
    __memzero(pChData,0x18390);
    CamOsMemRelease(pChData);
    g_tIspMidHandler.pChData[nSerialCh] = NULL;
    CamOsMutexUnlock(&g_tIspMidHandler.tGlobalLock);
    uVar3 = IspLogGetEn();
    if (-1 < (int)(uVar3 << 0x1f))
    {
        return;
    }
    CamOsPrintf("===== %s, %d end. ===== \n",__FUNCTION__,0x2b32);
}

int CameraOpen(CameraMode_e eMode)
{
    int iVar2;
    CameraOpenAttr_t tAttr;

    __memzero(&tAttr,0xa0);
    tAttr.eBayerID = eCamerBayerID_Invalid;
    tAttr.ePixelFmt = eCameraPixelFormat_Invalid;
    tAttr.eMode = eMode;
    iVar2 = MhalCameraOpen(&tAttr);
    if (0)
    {
    }
    return iVar2;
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
