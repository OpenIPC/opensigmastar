#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../common_isp_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "isp/mhal_vpe_isp.h"
#include "isp/mi_isp_internal.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../mload_common.h"
#include "../iford/hal_mload.h"
#include "../drv_mload.h"
#include "../iford/hal_isp_af.h"
#include "../drv_ms_isp_general.h"
#include "../drv_ms_rwcfg.h"
#include "../iford/iford_reg_dsc_dec0.h"
#include "../iford/iford_reg_dsc_dec1.h"
#include "../iford/iford_reg_dsc_enc0.h"
#include "../iford/iford_reg_dsc_enc1.h"
#include "../iford/iford_reg_isp0.h"
#include "../iford/iford_reg_isp1.h"
#include "../iford/iford_reg_isp2.h"
#include "../iford/iford_reg_isp_af1.h"
#include "../iford/iford_reg_isp_af.h"
#include "../iford/iford_reg_isp_alsc.h"
#include "../iford/iford_reg_isp_ci.h"
#include "../iford/iford_reg_isp_ct_spk.h"
#include "../iford/iford_reg_isp_decomp.h"
#include "../iford/iford_reg_isp_dmag_fbc.h"
#include "../iford/iford_reg_isp_dmag_fbd.h"
#include "../iford/iford_reg_isp_dmagr.h"
#include "../iford/iford_reg_isp_dmagw.h"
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
#include "../iford/iford_reg_isp_gain0.h"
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
#include "../iford/iford_reg_isp_vif.h"
#include "../iford/iford_reg_isp_wdma420.h"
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
#include "../iford/iford_reg_isp_ldc.h"
#include "../iford/iford_reg_sgrdma.h"
#include "../iford/iford_reg_sgrgrp.h"
#include "../iford/iford_reg_sgwdma.h"
#include "../iford/iford_reg_sgwgrp.h"
#include "../iford/hal_isp.h"
#include "../iford/hal_isp_shadow.h"
#include "../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../libcamera_iq_struct.h"
#include "../iford/iq_apiset.h"
#include "../isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../../../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../../../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../../../sensor/hal/chip/iford/inc/hal_sensor_if.h"
#include "../../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "sensor/mi_sensor_internal.h"
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../../../common/hal_common/mhal_earlyinit_para.h"
#include "../isplog.h"
#include "../libcamera.h"
#include "../isp_utility.h"
#include "../drv_isrcb.h"
#include "../common_isp_private.h"
#include "../../../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../../../vif/drv/pub/drv_vif_internal.h"
#include "vif/mi_vif_internal.h"
#include "../libcamera_private.h"
#include "../libcamera_module.h"
#include "../iford/hal_isp_private.h"
#include "../iford/hal_interrupt_handler.h"
#include "../../mi_isp_impl_datatype.h"
#include "../common_isp.h"
#include "../drv_isp_clk.h"
#include "../../cus3a/isp_cus3a_if.h"
#include "../drv_isp_work_pool.h"
#include "../mdrv_mload.h"
#include "../../../sys/hal_common/hal_cmdq_internal.h"
#include "../drv_cam_autoexposure_simple.h"
#include "../drv_cam_autowhitebalance_simple.h"

void LIBCAMERA_CameraIspAlgoSnrEarlyInitParam(MasterEarlyInitParam_t *pstEarlyInitParam, CommonIspChData_t *pIspChData);

typedef struct
{
    SEN_BAYER eBayer;
    SEN_RGBIR eRgbIr;
} T_TABLE_FOR_BAYER_RGBIR;
void COMMON_ISP_PROC_FrameStartProc(void *pData, void *pParam);
MS_S32 COMMON_ISP_PROC_FrameMetaDataInfoSaveToPool(CommonIspChData_t *pIspChData);
void COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(CommonIspChData_t *pIspChData, CUS3A_ALGO_TYPE_e eType, u8 bEn);
void COMMON_ISP_PROC_Cus3aReopenEvent(CommonIspChData_t *pIspChData);
MS_BOOL DRV_ISP_DMA_IsExtWdmaActEnable(DRV_ISP_HANDLE handle);
void COMMON_ISP_PROC_SensorFrameDoneISR(void *pData, void *pDevId);
void COMMON_ISP_PROC_FrameDoneProc(void *pData, void *pParam);
void COMMON_ISP_PROC_EarlyAwbDoneProc(void *pData, void *pParam);

HAL_ISP_HANDLE COMMON_ISP_GetHalHnd(MS_U32 uDevId);
DRV_ISP_HANDLE COMMON_ISP_GetDrvHnd(MS_U32 uDevId);
MS_BOOL COMMON_ISP_MODULE_GetIrqNum(MI_U32 uIspDevId, MI_U32 *puIspIrqNum);
MS_BOOL CommonIspInit(MS_U32 uDevId);
MS_BOOL CommonIspDeInit(MS_U32 uDevId);
MS_U16 COMMON_ISP_ReadRegWithBankAddr(u32 u32BankAddr);
MS_BOOL COMMON_ISP_SensorBindExist(MS_U32 nSensorID);
MS_BOOL COMMON_ISP_IsFrameMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput);
MS_BOOL COMMON_ISP_IsRealtimeMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput);
MS_BOOL COMMON_ISP_IsEnableHdrPipe(CameraMode_e eMode);
MS_BOOL COMMON_ISP_IsHdrType(MI_ISP_HDRType_e eHdrType);
MS_BOOL COMMON_ISP_IsHdrDcgType(MI_ISP_HDRType_e eHdrType);
MS_BOOL COMMON_ISP_IsRgbIrType(SEN_RGBIR eRgbIrId);
MS_BOOL COMMON_ISP_IsYuv(CameraPixelFmtDomain_e ePixelFmtDomain, CommonIspChData_t *pIspChData);
MS_BOOL COMMON_ISP_IsBayer(CameraPixelFmtDomain_e ePixelFmtDomain, CommonIspChData_t *pIspChData);
MS_BOOL COMMON_ISP_IsGamma16to12(CameraMode_e eMode, CameraHdrType_e eHdrType, CameraPixelFmtDomain_e ePixelFmtDomain);
MS_BOOL COMMON_ISP_IsRotMode(IspRotationType_e eRotType);
MS_BOOL COMMON_ISP_IsSync3aMode(CameraChGroup_e eSync3aGroup);
MS_BOOL COMMON_ISP_IsSameSync3aGroup(CameraChGroup_e eSync3aGroup, CommonIspChData_t *pIspChData);
void COMMON_ISP_Sync3aInit(CommonIspChData_t *pIspChData, CameraChGroup_e eChGroup, CameraSync3AType_e eSync3aType);
void COMMON_ISP_Sync3aDeInit(CommonIspChData_t *pIspChData);
MS_BOOL COMMON_ISP_IsSync3aStatsReady(CommonIspSync3aInfo_t *pSync3aInfo);
int COMMON_ISP_Do3AStatsPostProcessing(CommonIspSync3aInfo_t *pSync3aInfo, CameraAeStatsPostProcessing_e eAeStatsType, CameraAwbStatsPostProcessing_e eAwbStatsType);
MS_BOOL COMMON_ISP_Sync3aStatsFrameDoneProc(CommonIspChData_t *pIspChData);
void COMMON_ISP_Sync3aWdrFrameDoneProc(CommonIspChData_t *pIspChData, CommonIspProcFrameInfo_t *pIspProcFrameInfo);
u8 COMMON_ISP_IsBypassSensorSetting(CommonIspChData_t *pIspChData);
MS_U32 COMMON_ISP_GetVifChBySensorId(unsigned int nSensorId);
MS_U32 COMMON_ISP_GetMappingVifCh(CommonIspChData_t *pIspChData);
MS_U32 COMMON_ISP_SelectIspPipeSource(CommonIspChData_t *pIspChData);
CommonIspChData_t *COMMON_ISP_GetProcChData(CommonIspChData_t *pIspChData, MS_BOOL bNextChn);
MS_U64 COMMON_ISP_GetSensorFrmCnt(CommonIspChData_t *pIspChData);
void COMMON_ISP_SetSensorAeNotify(u32 nVifCh, CommonIspChData_t *pIspChData);
MS_U32 COMMON_ISP_ChnOpenedNum(MS_U32 uDevId);
int COMMON_ISP_RegisterCallbackAPI(CommonIspChData_t *pIspChData);
int COMMON_ISP_UnRegisterCallbackAPI(CommonIspChData_t *pIspChData);
CommonIspIrqStatus_e CommonIspCheckIrq(MI_U32 uIspDevId, CommonIspIrqMode_e eIspIrqMode);
void COMMON_ISP_CmdqReleaseService(u32 nDevId);
int COMMON_ISP_CmdqGetService(u32 nDevId);
int COMMON_ISP_CmdqInit(MS_U32 uDevId);
int COMMON_ISP_CmdqDeInit(MS_U32 uDevId);
int COMMON_ISP_CmdqReset(MS_U32 uDevId, MS_BOOL bResetIsp);
int COMMON_ISP_CmdqBuffGet(MS_U32 uDevId);
int COMMON_ISP_CmdqBuffKick(MS_U32 uDevId);
void COMMON_ISP_CmdqChangeIfCb(MS_U32 uDevId, CommonIspCmdqIfCb_e eIspCmdqIfCb);
void COMMON_ISP_CmdqPreSwitchMode(MS_U32 uDevId, MHAL_CMDQ_CmdqInterface_t *pstNewCmdqHnd, CommonIspCmdqIfCb_e eIspCmdqIfCb);
void COMMON_ISP_CmdqAddWaitEvent(MS_U32 uIspDevId, IspCmdqIrqEvent_e eIrqEvent, MS_BOOL bIsClrBeforeAdd, MS_BOOL bIsRealtimeMode);
void COMMON_ISP_MaskIspInput(MS_U32 uDevId, CommonIspChData_t *pIspChData, MS_U32 uIspPipe, MS_BOOL bMaskEn, MS_BOOL bShadowEn);
int COMMON_ISP_AllocDmaBuffer(MS_U32 uDevId, void *ptMemAlloc, char *pName, MS_U32 nReqSize, ss_phys_addr_t *pPhysAddr, void **pVirtAddr, ss_miu_addr_t *pMiuAddr, MS_BOOL bCache);
int COMMON_ISP_FreeDmaBuffer(MS_U32 uDevId, ss_miu_addr_t nMiuAddr, void *pVirt, MS_U32 nBufSize);
int COMMON_ISP_CmdqReleaseBuffer(CommonIspChData_t *pIspChData);
int COMMON_ISP_CmdqAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus);
int COMMON_ISP_3dnrReleaseBuffer(CommonIspChData_t *pIspChData, MS_BOOL bIs3Dnr, MS_BOOL bIsRot);
int COMMON_ISP_RotAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus);
int CameraIspAlgo_FPN_AllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, u32 nWidth, u32 nHeight);
void COMMON_ISP_3dnrGetConfigByLevel(MS_U32 n3DnrLevel, MS_U32 *pnDnrEngineToEnableNum, Isp3dnrCompressLevel_e *ptDnrEngineCompressLevel);
int COMMON_ISP_3dnrAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus);
int COMMON_ISP_WdrReleaseBuffer(CommonIspChData_t *pIspChData);
int COMMON_ISP_WdrAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus);
int COMMON_ISP_StatsReleaseBuffer(CommonIspChData_t *pIspChData);
int COMMON_ISP_StatsAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus);
int COMMON_ISP_HdrPipeReleaseBuffer(CommonIspChData_t *pIspChData);
int COMMON_ISP_HdrPipeAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus);
int COMMON_ISP_MloadInit(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData);
int COMMON_ISP_MloadDeInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_IqSizeInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_3aIqConfig(CommonIspChData_t *pIspChData);
void COMMON_ISP_SwitchIqIndex(CommonIspChData_t *pIspChData);
void COMMON_ISP_SwitchIqPerFrameIndex(CommonIspChData_t *pIspChData);
void COMMON_ISP_SyncIqShdPerFrame(CommonIspChData_t *pIspChData);
void COMMON_ISP_ApplyBypassMode(CommonIspChData_t *pIspChData, MS_U16 nDgainMode);
void CameraISP_UpdateIqDirtyShd(CommonIspChData_t *pChData);
void COMMON_ISP_UpdateIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
int COMMON_ISP_ProcFrameIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
int CameraIspAlgo_DoWdrStitchingLpf(IqCfgHandle ptIq, IspProcStitchWdrInfo *ptWdrInfo);
void COMMON_ISP_WdrInit(CommonIspChData_t *pIspChData, ss_miu_addr_t nWdr0Addr, ss_miu_addr_t nWdr1Addr);
void COMMON_ISP_WdrDeInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_WdrUpdate(CommonIspChData_t *pIspChData);
void COMMON_ISP_RunModeInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_HdrPipeInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_HdrPipeDeInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_InsideLdcInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_InsideLdcDeinit(CommonIspChData_t *pIspChData);
MS_S32 COMMON_ISP_InsideLdcConfig(MS_U32 uDevId, MS_U32 uChnId, MI_ISP_LdcAttr_t stParam);
void COMMON_ISP_InsideLdcOnline(CommonIspChData_t *pIspChData);
void COMMON_ISP_InsideLdcOffline(CommonIspChData_t *pIspChData);
void COMMON_ISP_InsideLdcUpdate(CommonIspChData_t *pIspChData);
void COMMON_ISP_3dnrInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_3dnrDeInit(CommonIspChData_t *pIspChData);
void COMMON_ISP_3dnrSoftwareResetAfter1stFrame(CommonIspChData_t *pIspChData);
void COMMON_ISP_3dnrEnable(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
void COMMON_ISP_3dnrUpdate(CommonIspChData_t *pIspChData);
void COMMON_ISP_AwbSwitchSourceHdrPipe(CommonIspChData_t *pIspChData);
void COMMON_ISP_HistoSwitchSourceHdrPipe(CommonIspChData_t *pIspChData);
void COMMON_ISP_AckTie1Cfg(CommonIspChData_t *pIspChData, u32 nPipe, u8 u8AckTieMask);
void COMMON_ISP_AeAwbIntsIssueWorkaround(CommonIspChData_t *pIspChData, MS_BOOL bIsRealtimeMode);
void COMMON_ISP_PipeActionUpdate(CommonIspChData_t *pIspChData);
int COMMON_ISP_FullConfig(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState);
void COMMON_ISP_3aFrameCntInit(CommonIspChData_t *pIspChData, u32 nSerialCh);
MS_U32 COMMON_ISP_GetBypassCus3A(u32 nDevId, u32 nCh);
void COMMON_ISP_SetBypassCus3A(MS_U32 nDevId, MS_U32 nCh, MS_U32 u32Mode, MS_BOOL bIsBypass);
int COMMON_ISP_GetStatusChnCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn);
int COMMON_ISP_EnableChnCus3A(u32 nDevId, unsigned int nSerialCh, u32 uCus3aFlag);
int COMMON_ISP_EnableCus3A(u32 nDevId, unsigned int nSerialCh, Cus3AEnable_t *pEn);
int COMMON_ISP_EnableChnInject3aProc(u32 nDevId, u32 nSerialCh, MS_BOOL bInject3aEn);
int COMMON_ISP_EnableInject3aProcs(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn);
int COMMON_ISP_Cus3aTriggerEvent(u32 nDevId, u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);
CameraPixelFmtDomain_e COMMON_ISP_MiPixelFormatToDomain(MI_SYS_PixelFormat_e eFmt, MI_SYS_DataPrecision_e eDataPrecision, MHalIspTopInputMode_e eInputMode, MS_U32 u32DmaFbcEn);
CameraBayerID_e COMMON_ISP_MiPixelFormatToBayerId(MI_SYS_PixelFormat_e eFmt);
CameraYuvOrder_e COMMON_ISP_MiPixelFormatToYuvOrder(MI_SYS_PixelFormat_e eFmt, MS_BOOL *pSwapYC, MS_BOOL *pSwapUV);
MS_U32 COMMON_ISP_MHalSensorBindIdToIspSensorBindId(MHalVpeSensorID_e eMHalSensorBindId);
void COMMON_ISP_3aIqCreate(CommonIspChData_t *pIspChData, IspAlgoInputHandle *pAlgoInputHandle);
void COMMON_ISP_InitChnSensor(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId);
int COMMON_ISP_InitChnFmt(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId, CameraYuvOrder_e eYuvOrder, MS_U32 u32AllocFailStatus);
int COMMON_ISP_InitIspAttr(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId, CameraYuvOrder_e eYuvOrder, MS_U32 u32AllocFailStatus);
MS_BOOL COMMON_ISP_DumpDebugInfo(MI_U32 uDevId);
int COMMON_ISP_BindVifWdma2IspDevice(MS_U32 nVpeBindWdmaId, MS_U32 nIspDevId);
int COMMON_ISP_UnbindVifWdma2IspDevice(MS_U32 nVpeBindWdmaId);
int COMMON_ISP_GetIspDeviceMapByWdmaId(MS_U32 nVpeBindWdmaId, MS_U32 *pu32IspDevId);
void COMMON_ISP_ChnClose(CommonIspChData_t *pIspChData, IspCloseState_e eIspCloseState);
MS_BOOL COMMON_ISP_Create(MI_ISP_IMPL_ChnRes_t *pstCommonIspChnRes, MI_ISP_IMPL_SubChnRes_t *pstCommonIspSubChnRes, MI_ISP_ChannelAttr_t *pstChAttr);
MS_BOOL COMMON_ISP_Open(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes);
MS_BOOL COMMON_ISP_Close(MS_U32 uDevId, MS_U32 uChnId);
MS_BOOL COMMON_ISP_Reset(MS_U32 uDevId);
MS_S32 COMMON_ISP_PmPreSuspend(MI_U32 uIspDevId, MI_BOOL bEnWaitProcDone);
MS_S32 COMMON_ISP_PmExitSuspend(MI_U32 uIspDevId);
MS_S32 COMMON_ISP_PmSuspend(MI_U32 uIspDevId);
MS_S32 COMMON_ISP_PmResume(MI_U32 uIspDevId);
MS_S32 COMMON_ISP_PmResumeNotify(MI_U32 uIspDevId);

MS_S32 g_u32IspCmdqLoaclAvailableID[1] = {-1};
int g_s32IspIsrNum[1];
IspMidSysInfo_t g_stCommonIspSysInfo;
static u32 g_u32IspBypassCus3A[1][4];
MS_U32 g_u32Wdma2IspDevIdMap[12];

MS_BOOL COMMON_ISP_MODULE_GetIrqNum(MI_U32 uIspDevId, MI_U32 *puIspIrqNum)
{
    if (uIspDevId == 0)
    {
        *puIspIrqNum = DRV_ISP_MODULE_GetIrqNum(uIspDevId);
        return uIspDevId;
    }
    if (IspLogGetEn() & 2)
        CamOsPrintf("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, uIspDevId);
    return 0xff;
}

MS_BOOL CommonIspInit(MS_U32 uDevId)
{
    MS_BOOL MVar1;
    HAL_ISP_HANDLE pvVar2;
    u32 uVar3;
    IspPipeModule_e eIspModuleId;
    IspPipeModule_e IVar4;
    u32 u32ClkNode;
    u32 uVar5;

    pvVar2 = COMMON_ISP_GetHalHnd(uDevId);
    if (pvVar2 == (HAL_ISP_HANDLE)0x0)
    {
        MVar1 = 0xff;
    }
    else
    {
        u32ClkNode = 0;
        do
        {
            uVar5 = u32ClkNode + 1;
            DRV_ISP_CLK_ClkOnOff(u32ClkNode,1);
            u32ClkNode = uVar5;
        } while (uVar5 != 4);
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1f) < 0)
        {
            pvVar2 = COMMON_ISP_GetHalHnd(uDevId);
            CamOsPrintf("[%d]===== [%s] ===== Hal=0x%x\n",uDevId,"CommonIspInit",(u32)pvVar2);
        }
        HalIspInitHw(g_stDrvIspHnd[uDevId].hHalIspHnd);
        HalIspInitSwIfWdma(g_stDrvIspHnd[uDevId].hHalIspHnd);
        HalIspEnableInt(g_stDrvIspHnd[uDevId].hHalIspHnd);
        HalIspIrqClearCounter(uDevId);
        eIspModuleId = E_ISP_MODULE_MIRROR;
        do
        {
            IVar4 = eIspModuleId + E_ISP_MODULE_HDR;
            DRV_ISP_ModuleDown(g_stDrvIspHnd + uDevId,eIspModuleId,NULL);
            eIspModuleId = IVar4;
        } while (IVar4 != E_ISP_MODULE_CMDQ);
        MVar1 = 1;
    }
    return MVar1;
}

MS_BOOL CommonIspDeInit(MS_U32 uDevId)
{
    MS_BOOL MVar1;
    IspPipeModule_e eIspModuleId;
    IspPipeModule_e IVar2;
    u32 u32ClkNode;
    u32 uVar3;

    if (uDevId == 0)
    {
        u32ClkNode = 0;
        do
        {
            uVar3 = u32ClkNode + 1;
            DRV_ISP_CLK_ClkOnOff(u32ClkNode,0);
            u32ClkNode = uVar3;
        } while (uVar3 != 4);
        eIspModuleId = E_ISP_MODULE_MIRROR;
        do
        {
            IVar2 = eIspModuleId + E_ISP_MODULE_HDR;
            DRV_ISP_ModuleDown(g_stDrvIspHnd,eIspModuleId,NULL);
            eIspModuleId = IVar2;
        } while (IVar2 != E_ISP_MODULE_CMDQ);
        MVar1 = 1;
    }
    else
        MVar1 = 0;
    return MVar1;
}

MS_U16 COMMON_ISP_ReadRegWithBankAddr(u32 u32BankAddr)
{
    u32 u32RiuAddrBase;

    u32RiuAddrBase = LIBCAMERA_MODULE_IspGetRiuAddrBase();
    return *(MS_U16 *)((u32BankAddr & 0xffffff) * 2 + u32RiuAddrBase);
}

MS_BOOL COMMON_ISP_SensorBindExist(MS_U32 nSensorID)
{
    MS_BOOL bVal;
    MI_S32 s32Ret;

    if (nSensorID < 3)
    {
        s32Ret = g_mi_sensor_internal_apis.DRV_SENSOR_IF_Exist(nSensorID);
        bVal = s32Ret == 0;
    }
    else
    {
        bVal = false;
    }
    return bVal;
}

MS_BOOL COMMON_ISP_IsFrameMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput)
{
    MS_BOOL bVal;

    if (eMode < eRealTimeModeYUV)
    {
        if (eMode < eFrameModeNoHDR)
        {
            bVal = false;
        }
        else
        {
            bVal = true;
        }
    }
    else
    {
        bVal = eMode - eFrameModeYUV < 3;
    }
    if (E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE < eInput)
    {
        if (eInput == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DSP_MODE)
        {
            bVal = true;
        }
        return bVal;
    }
    if (eInput != E_MHAL_ISP_INPUT_MODE_INVALID)
    {
        bVal = true;
    }
    return bVal;
}

MS_BOOL COMMON_ISP_IsRealtimeMode(CameraMode_e eMode, MHalIspTopInputMode_e eInput)
{
    MS_BOOL bIsFrameMode;

    bIsFrameMode = COMMON_ISP_IsFrameMode(eMode, eInput);
    return bIsFrameMode == 0;
}

MS_BOOL COMMON_ISP_IsEnableHdrPipe(CameraMode_e eMode)
{
    return (eMode & ~eFrameModeNoHDR) == eRealTimeModeHDR || eMode == eDspModeHDR;
}

MS_BOOL COMMON_ISP_IsRgbIrType(SEN_RGBIR eRgbIrId)
{
    return eRgbIrId < RGBIR_NONE;
}

MS_BOOL COMMON_ISP_IsYuv(CameraPixelFmtDomain_e ePixelFmtDomain, CommonIspChData_t *pIspChData)
{
    if (1 < (u32)(ePixelFmtDomain + ~eCameraPixelFmtDomain_Bayer16BPP))
    {
        if (!pIspChData)
        {
            return 0;
        }
        if (1 < (u32)(pIspChData->_eIspOpenPixelFmtDomain + ~eCameraPixelFmtDomain_Bayer16BPP))
        {
            return pIspChData->_eIspRunMode == eIspRunMode_FrameModeYuv;
        }
    }
    return 0x01;
}

MS_BOOL COMMON_ISP_IsBayer(CameraPixelFmtDomain_e ePixelFmtDomain, CommonIspChData_t *pIspChData)
{
    MS_BOOL bIsYuv;

    bIsYuv = COMMON_ISP_IsYuv(ePixelFmtDomain, pIspChData);
    return bIsYuv == 0;
}

MS_BOOL COMMON_ISP_IsGamma16to12(CameraMode_e eMode, CameraHdrType_e eHdrType, CameraPixelFmtDomain_e ePixelFmtDomain)
{
    MS_BOOL MVar1;
    MI_BOOL bVar2;

    MVar1 = COMMON_ISP_IsEnableHdrPipe(eMode);
    if ((MVar1 == 0) && (MVar1 = COMMON_ISP_IsHdrType(eHdrType), MVar1 == 0))
    {
        bVar2 = ePixelFmtDomain == eCameraPixelFmtDomain_Bayer16BPP;
    }
    else
        bVar2 = 1;
    return bVar2;
}

MS_BOOL COMMON_ISP_IsRotMode(IspRotationType_e eRotType)
{
    if (eIspRotationType_270_Mirror < eRotType)
    {
        return 0;
    }
    return (1 << (eRotType & 0xff) & 0xcaU) != 0;
}

unsigned int g_nIspDbgSkipFuncFlag;

CommonIspDev_t g_stCommonIspDev[1];

u8 COMMON_ISP_IsBypassSensorSetting(CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    u8 uVar2;
    CommonIspChData_t *pIspChData_00;
    int iVar3;
    CameraChGroup_e eSync3aGroup;
    CommonIspChData_t **ppCVar4;

    if (pIspChData->_bIspInject3aProc == 0)
    {
        eSync3aGroup = pIspChData->eSync3aGroupId;
        MVar1 = COMMON_ISP_IsSync3aMode(eSync3aGroup);
        uVar2 = 0;
        if ((MVar1 != 0) && (uVar2 = 0, (pIspChData->eSync3aType & E_CAMERA_SYNC3A_TYPE_SINGLE_SNR) != E_CAMERA_SYNC3A_TYPE_NONE))
        {
            iVar3 = 0;
            ppCVar4 = g_stCommonIspDev[0]._pIspChDatas;
            do
            {
                pIspChData_00 = *ppCVar4;
                MVar1 = COMMON_ISP_IsSameSync3aGroup(eSync3aGroup,pIspChData_00);
                if (MVar1 == 1)
                    goto LAB_60031572;
                iVar3 = iVar3 + 1;
                ppCVar4 = ppCVar4 + 1;
            } while (iVar3 != 4);
            pIspChData_00 = NULL;
        LAB_60031572:
            uVar2 = 0;
            if (pIspChData_00 != pIspChData)
                uVar2 = 1;
        }
    }
    else
        uVar2 = 1;
    return uVar2;
}

MS_U32 COMMON_ISP_GetVifChBySensorId(unsigned int nSensorId)
{
    MS_BOOL bRet;
    int s32Ret2;
    u32 u32Val;
    char *szFmt;
    MI_S32 s32Ret;
    MI_S32 s32Ret3;
    u32 u32Val2;

    bRet = COMMON_ISP_SensorBindExist(nSensorId);
    if (bRet)
    {
        u32Val2 = (u32)(u8)u32Val2;
        s32Ret2 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_SnrPad2GroupId((u8)nSensorId, (u8 *)((int)&u32Val2 + 1), NULL);
        if (s32Ret2 == -1)
        {
            if (!(IspLogGetEn() & 2))
            {
                return -1;
            }
            u32Val = u32Val2 >> 8 & 0xff;
            szFmt = "[%s] Invalid group ID, Sensor ID = 0x%x, nGroupID = 0x%x\n";
        }
        else
        {
            s32Ret3 = g_mi_vif_internal_apis.DRV_VIF_Group2DevId(ISP_PART(u32Val2, u8, 1), (MI_U8 *)((int)&u32Val2 + 2));
            if (s32Ret3 == -1)
            {
                if (!(IspLogGetEn() & 2))
                {
                    return -1;
                }
                u32Val = u32Val2 >> 0x10 & 0xff;
                nSensorId = u32Val2 >> 8 & 0xff;
                szFmt = "[%s] Invalid Device ID, nGroupID = 0x%x, nDevID = 0x%x\n";
            }
            else
            {
                s32Ret = g_mi_vif_internal_apis.DRV_VIF_Dev2ChnId(ISP_PART(u32Val2, u8, 2), (MI_U8 *)((int)&u32Val2 + 3));
                if (s32Ret != -1)
                {
                    return u32Val2 >> 0x18;
                }
                if (!(IspLogGetEn() & 2))
                {
                    return -1;
                }
                u32Val = u32Val2 >> 0x18;
                nSensorId = u32Val2 >> 0x10 & 0xff;
                szFmt = "[%s] Invalid VifCh ID, nDevID = 0x%x, nVifCh = 0x%x\n";
            }
        }
        CamOsPrintf(szFmt, __FUNCTION__, nSensorId, u32Val);
    }
    return -1;
}

MS_U32 COMMON_ISP_GetMappingVifCh(CommonIspChData_t *pIspChData)
{
    u32 u32IspWdmaBindId;
    MS_U32 u32VifChBySensorId;

    if (!pIspChData)
    {
        u32IspWdmaBindId = -1;
    }
    else
    {
        u32IspWdmaBindId = pIspChData->_uIspWdmaBindId;
        if (u32IspWdmaBindId == -1)
        {
            u32VifChBySensorId = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
            return u32VifChBySensorId;
        }
    }
    return u32IspWdmaBindId;
}

MS_U32 COMMON_ISP_SelectIspPipeSource(CommonIspChData_t *pIspChData)
{
    MS_U32 MVar1;

    if (pIspChData == NULL)
    {
        MVar1 = 0xffffffff;
    }
    else
    {
        MVar1 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
        g_mi_vif_internal_apis.DRV_VIF_SwitchRealtimeVifCh (pIspChData->_uIspDevId, *(void **)((int)g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd + 0x210),0,MVar1);
        MVar1 = 0;
    }
    return MVar1;
}

CommonIspChData_t *COMMON_ISP_GetProcChData(CommonIspChData_t *pIspChData, MS_BOOL bNextChn)
{
    u32 uVar1;
    CommonIspChData_t *pCVar2;
    int iVar3;
    u32 uVar4;
    u32 uVar5;

    uVar1 = 0;
    uVar4 = 0;
    if (pIspChData != NULL)
    {
        uVar1 = pIspChData->_uIspDevId;
        uVar4 = pIspChData->_uIspChnId;
    }
    iVar3 = 4;
    do
    {
        if (bNextChn == 0)
        {
            uVar5 = uVar4 + 3;
        }
        else
            uVar5 = uVar4 + 1;
        uVar4 = uVar5 & 3;
        pCVar2 = g_stCommonIspDev[uVar1]._pIspChDatas[uVar4];
    } while (((pCVar2 == NULL) || (pCVar2->_bIspChnEn == 0)) && (iVar3 = iVar3 + -1, iVar3 != 0));
    return pCVar2;
}

MS_U64 COMMON_ISP_GetSensorFrmCnt(CommonIspChData_t *pIspChData)
{
    MI_U64 (*UNRECOVERED_JUMPTABLE)(MI_U32);
    MS_U32 MVar1;
    MI_U64 MVar2;

    MVar1 = COMMON_ISP_GetMappingVifCh(pIspChData);
    UNRECOVERED_JUMPTABLE = g_mi_vif_internal_apis.DRV_VIF_GetSensorFrmCnt64;
    if (MVar1 != 0xffffffff)
    {
        MVar1 = COMMON_ISP_GetMappingVifCh(pIspChData);
        MVar2 = (*UNRECOVERED_JUMPTABLE)(MVar1);
        return MVar2;
    }
    return 0;
}

void COMMON_ISP_SetSensorAeNotify(u32 nVifCh, CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    u32 uVar2;

    MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
    if ((MVar1 != 0) && ((nVifCh & 3) == 0))
    {
        g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify(nVifCh,E_SENSOR_FRAME_ACTIVE);
        uVar2 = DRV_ISP_VifGetHdrChOffset();
        nVifCh = nVifCh + uVar2;
    }
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify(nVifCh,E_SENSOR_FRAME_ACTIVE);
}

MS_U32 COMMON_ISP_ChnOpenedNum(MS_U32 uDevId)
{
    MS_U32 MVar1;
    int iVar2;
    CommonIspChData_t **ppCVar3;

    iVar2 = 0;
    MVar1 = 0;
    ppCVar3 = g_stCommonIspDev[uDevId]._pIspChDatas;
    do
    {
        if ((*ppCVar3 != NULL) && ((*ppCVar3)->_bIspChnEn != 0))
            MVar1 = MVar1 + 1;
        iVar2 = iVar2 + 1;
        ppCVar3 = ppCVar3 + 1;
    } while (iVar2 != 4);
    return MVar1;
}

int COMMON_ISP_RegisterCallbackAPI(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE pvVar1;
    void *pData;
    int iVar2;

    pData = (void *)pIspChData->_uIspDevId;
    pvVar1 = COMMON_ISP_GetDrvHnd((MS_U32)pData);
    if (((pvVar1 == (DRV_ISP_HANDLE)0x0) || (iVar2 = DRV_ISP_RegisterCallback (g_stDrvIspHnd + (int)pData,E_ISP_CB_TYPE_FRAME_DONE, COMMON_ISP_PROC_FrameDoneProc,pData), iVar2 != 0)) || (iVar2 = DRV_ISP_RegisterCallback (g_stDrvIspHnd + (int)pIspChData->_uIspDevId,E_ISP_CB_TYPE_FRAME_START, COMMON_ISP_PROC_FrameStartProc,(void *)pIspChData->_uIspDevId), iVar2 != 0) )
    {
        iVar2 = -1;
    }
    else
    {
        DRV_ISP_RegisterCallback(g_stDrvIspHnd + (int)pIspChData->_uIspDevId,E_ISP_CB_TYPE_ISP_AWB_DONE, COMMON_ISP_PROC_EarlyAwbDoneProc,(void *)pIspChData->_uIspDevId);
        iVar2 = 0;
    }
    return iVar2;
}

int COMMON_ISP_UnRegisterCallbackAPI(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDrvHnd;
    int s32Val;
    DrvIspCbType_e eID;
    DrvIspCbType_e stDrvIspCbTypee;

    stDrvHnd = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (stDrvHnd == (DRV_ISP_HANDLE)0)
    {
        s32Val = -1;
    }
    else
    {
        eID = E_ISP_CB_TYPE_FRAME_DONE;
        do
        {
            stDrvIspCbTypee = eID + E_ISP_CB_TYPE_FRAME_START;
            DRV_ISP_RegisterCallback(g_stDrvIspHnd + pIspChData->_uIspDevId, eID, (DrvIspCallback)0, NULL);
            eID = stDrvIspCbTypee;
        } while (stDrvIspCbTypee != E_ISP_CB_TYPE_MAX);
        s32Val = 0;
    }
    return s32Val;
}

CommonIspIrqStatus_e CommonIspCheckIrq(MI_U32 uIspDevId, CommonIspIrqMode_e eIspIrqMode)
{
    u32 uVar1;
    DRV_ISP_HANDLE pvVar2;
    int iVar3;
    CommonIspIrqStatus_e CVar4;
    CommonIspIrqStatus_e eIrqStatus;

    eIrqStatus = E_COMMON_ISP_IRQ_NONE;
    if (uIspDevId == 0)
    {
        pvVar2 = COMMON_ISP_GetDrvHnd(0);
        if (pvVar2 != (DRV_ISP_HANDLE)0x0)
        {
            iVar3 = DRV_ISP_ISR_Isr(0,g_stDrvIspHnd,eIspIrqMode,(IspIrqStatus_e *)&eIrqStatus);
            CVar4 = eIrqStatus;
            if (iVar3 == 0)
                goto LAB_6003180c;
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
            {
                CamOsPrintf("[%s] ISP device ID(%d) Line: %d Error!\n","CommonIspCheckIrq",0,0x490);
                CVar4 = E_COMMON_ISP_IRQ_NONE;
                goto LAB_6003180c;
            }
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n","CommonIspCheckIrq",uIspDevId);
    }
    CVar4 = E_COMMON_ISP_IRQ_NONE;
LAB_6003180c:
    return CVar4;
}

void COMMON_ISP_CmdqReleaseService(u32 nDevId)
{
    HAL_CMDQ_internal_apis_t *pInternalApis;

    if (g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd)
    {
        pInternalApis = HAL_CMDQ_GetInternalApis();
        pInternalApis->mhal_cmdq_ReleaseSysCmdqService(g_u32IspCmdqLoaclAvailableID[nDevId]);
        g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd = NULL;
    }
    if (g_u32IspCmdqLoaclAvailableID[nDevId] != -1)
    {
        pInternalApis = HAL_CMDQ_GetInternalApis();
        pInternalApis->mhal_cmdq_ReleaseId(g_u32IspCmdqLoaclAvailableID[nDevId]);
        g_u32IspCmdqLoaclAvailableID[nDevId] = -1;
    }
}

int COMMON_ISP_CmdqGetService(u32 nDevId)
{
    u32 uVar1;
    int iVar3;
    u32 uVar4;
    struct MHAL_CMDQ_CmdqInterface_s *pMVar5;
    MHAL_CMDQ_BufDescript_t tCmdqBufDesp;

    if (g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd == NULL)
    {
        CamOsMemset(&tCmdqBufDesp,0,8);
        tCmdqBufDesp.u32CmdqBufSizeAlign = 0x20;
        uVar1 = HalIspGetCmdqBuffSizePerFrame();
        tCmdqBufDesp.u32CmdqBufSize = uVar1 << 2;
        iVar3 = HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetFreeId();
        g_u32IspCmdqLoaclAvailableID[nDevId] = iVar3;
        if (iVar3 < 0)
        {
            uVar4 = IspLogGetEn();
            if ((int)(uVar4 << 0x1e) < 0)
                CamOsPrintf("[%s] Can\'t Get ISP CmdQ Free ID!!\n","COMMON_ISP_CmdqGetService");
        }
        else
        {
            pMVar5 = HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetSysCmdqService(g_u32IspCmdqLoaclAvailableID[nDevId],&tCmdqBufDesp,0);
            g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd = pMVar5;
            if (pMVar5 != NULL)
            {
                uVar4 = IspLogGetEn();
                if ((int)(uVar4 << 0x1f) < 0)
                    CamOsPrintf("[Dev %d]CmdQ Free ID = %d, IspLocalCmdQHnd = 0x%x\n",nDevId, g_u32IspCmdqLoaclAvailableID[nDevId], (u32)g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd);
                (*(g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd)->MHAL_CMDQ_SetTimeout) (g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd,0x938580c0);
                goto LAB_60031984;
            }
            COMMON_ISP_CmdqReleaseService(nDevId);
            uVar4 = IspLogGetEn();
            if ((int)(uVar4 << 0x1e) < 0)
                CamOsPrintf("[%s] Error, Can\'t get CmdQ Service!! CmdQ ID = %d\n", "COMMON_ISP_CmdqGetService",g_u32IspCmdqLoaclAvailableID[nDevId]);
        }
        iVar3 = -1;
    }
    else
    {
    LAB_60031984:
        iVar3 = 0;
    }
    return iVar3;
}

int COMMON_ISP_CmdqInit(MS_U32 uDevId)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    u32 u32Val;

    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDRVISPHANDLE == (DRV_ISP_HANDLE)0)
    {
        s32Val = -1;
    }
    else
    {
        stDRVISPHANDLE = g_stDrvIspHnd + uDevId;
        DRV_ISP_ForceCmdqIrq(stDRVISPHANDLE, 1, 0);
        DRV_ISP_ForceCmdqIrq(stDRVISPHANDLE, 0x100000, 0);
        DRV_ISP_ForceCmdqIrq(stDRVISPHANDLE, 4, 0);
        DRV_ISP_ClrCmdqIrq(stDRVISPHANDLE, 1);
        DRV_ISP_ClrCmdqIrq(stDRVISPHANDLE, 0x100000);
        DRV_ISP_ClrCmdqIrq(stDRVISPHANDLE, 4);
        DRV_ISP_MaskCmdqIrq(stDRVISPHANDLE, 1, 0);
        if (g_stCommonIspDev[uDevId].hIspCmdqBufPoolHnd != (BufPoolHandle)0)
        {
            BufPoolFlush(g_stCommonIspDev[uDevId].hIspCmdqBufPoolHnd);
        }
        g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex = 0;
        while (u32Val = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex, u32Val < 2)
        {
            g_stCommonIspDev[uDevId].hIspCmdqBufWorkingHnd[u32Val] = (BufHandle)0;
            g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[u32Val] = 0;
            g_stCommonIspDev[uDevId].bIspCmdqBufWorkingDirtyStatus[u32Val] = 0;
            g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex = u32Val + 1;
        }
        s32Val = 0;
        g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex = 0;
        g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum = 0;
    }
    return s32Val;
}

int COMMON_ISP_CmdqDeInit(MS_U32 uDevId)
{
    DRV_ISP_HANDLE stDrvHnd;
    int s32Val;

    stDrvHnd = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDrvHnd == (DRV_ISP_HANDLE)0)
    {
        s32Val = -1;
    }
    else
    {
        COMMON_ISP_CmdqInit(uDevId);
        DRV_ISP_MaskCmdqIrq(g_stDrvIspHnd + uDevId, 1, 0x01);
        s32Val = 0;
    }
    return s32Val;
}

int COMMON_ISP_CmdqReset(MS_U32 uDevId, MS_BOOL bResetIsp)
{
    MS_S32 s32Ret;
    MHAL_CMDQ_CmdqInterface_t *pIspLocalCmdqHnd;

    pIspLocalCmdqHnd = g_stCommonIspDev[uDevId]._pstIspLocalCmdqHnd;
    if (bResetIsp)
    {
        HalIspIrqResetIp(g_stDrvIspHnd[uDevId].hHalIspHnd, 1);
    }
    if (pIspLocalCmdqHnd)
    {
        pIspLocalCmdqHnd->MHAL_CMDQ_ClearTriggerEvent(pIspLocalCmdqHnd);
        pIspLocalCmdqHnd->MHAL_CMDQ_CmdqAbortBuffer(pIspLocalCmdqHnd);
        s32Ret = pIspLocalCmdqHnd->MHAL_CMDQ_CmdqResetEngine(pIspLocalCmdqHnd);
        if (s32Ret)
        {
            ISPMID_ERR("[%s] Reset Cmdq Fail\n", __FUNCTION__);
        }
        pIspLocalCmdqHnd->MHAL_CMDQ_ClearTriggerEvent(pIspLocalCmdqHnd);
    }
    return 0;
}

int COMMON_ISP_CmdqBuffGet(MS_U32 uDevId)
{
    void *src;
    void *dest;
    int s32Val;
    BufHandle stBufHandle;
    u32 u32IspCmdqBufWorkingWriteIndex2;
    u32 u32Val2;

    u32Val2 = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex;
    stBufHandle = g_stCommonIspDev[uDevId].hIspCmdqBufWorkingHnd[u32Val2];
    u32IspCmdqBufWorkingWriteIndex2 = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[u32Val2];
    if (g_stCommonIspDev[uDevId].hIspCmdqBufPoolHnd == (BufPoolHandle)0)
    {
        ISPMID_DBG("[%s] hIspCmdqBufPoolHnd == NULL\n", __FUNCTION__);
        return -1;
    }
    if (!u32IspCmdqBufWorkingWriteIndex2)
    {
        src = NULL;
    }
    else
    {
        if (stBufHandle == (BufHandle)0)
        {
            u32IspCmdqBufWorkingWriteIndex2 = 0;
            src = NULL;
        }
        else
        {
            src = BufGetVirtAddr(stBufHandle);
            if (!src)
            {
                u32IspCmdqBufWorkingWriteIndex2 = 0;
            }
        }
        g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[u32Val2] = 0;
    }
    if (stBufHandle == (BufHandle)0)
    {
        stBufHandle = BufPoolGet(g_stCommonIspDev[uDevId].hIspCmdqBufPoolHnd);
    }
    else
    {
        u32Val2 = (u32Val2 + 1) & 1;
        stBufHandle = BufPoolForceGet(g_stCommonIspDev[uDevId].hIspCmdqBufPoolHnd);
    }
    if (stBufHandle == (BufHandle)0)
    {
        s32Val = -1;
        u32IspCmdqBufWorkingWriteIndex2 = 0;
    }
    else
    {
        dest = BufGetVirtAddr(stBufHandle);
        if (src)
        {
            s32Val = 0;
            if (!dest)
                goto next;
            CamOsMemcpy(dest, src, u32IspCmdqBufWorkingWriteIndex2 << 3);
        }
        s32Val = 0;
    }
next:
    g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex = u32Val2;
    g_stCommonIspDev[uDevId].hIspCmdqBufWorkingHnd[u32Val2] = stBufHandle;
    g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[u32Val2] = u32IspCmdqBufWorkingWriteIndex2;
    return s32Val;
}

int COMMON_ISP_CmdqBuffKick(MS_U32 uDevId)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pMVar1;
    MHAL_CMDQ_CmdqInterface_t *pMVar2;
    u32 uVar3;
    u32 uVar4;
    MS_U32 (*p_Var5)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MultiCmdBufMask_t *, MS_U16);

    uVar4 = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex;
    pMVar2 = g_stCommonIspDev[uDevId]._pstIspCurCmdqHnd;
    uVar3 = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[uVar4];
    if ((pMVar2 != NULL) && (uVar3 != 0))
    {
        p_Var5 = pMVar2->MHAL_CMDQ_WriteRegCmdqMaskMulti;
        pMVar1 = BufGetVirtAddr(g_stCommonIspDev[uDevId].hIspCmdqBufWorkingHnd[uVar4]);
        (*p_Var5)(pMVar2,pMVar1,(MS_U16)uVar3);
    }
    g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[uVar4] = 0;
    if (g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum < uVar3)
    {
        g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum = uVar3;
    }
    else
        g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum = g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum;
    if ((pMVar2 != NULL) && (g_stCommonIspDev[uDevId]._pstIspLocalCmdqHnd == pMVar2))
        (*pMVar2->MHAL_CMDQ_KickOffCmdq)(pMVar2);
    return 0;
}

void COMMON_ISP_CmdqChangeIfCb(MS_U32 uDevId, CommonIspCmdqIfCb_e eIspCmdqIfCb)
{
    HAL_ISP_HANDLE stHALISPHANDLE;
    IspCmdqIf_t *pNew;
    void *pCmdDelay;

    stHALISPHANDLE = COMMON_ISP_GetHalHnd(uDevId);
    if (stHALISPHANDLE == (HAL_ISP_HANDLE)0)
    {
        return;
    }
    pNew = &g_stCommonIspDev[uDevId].stIspRegCmdqIf;
    if (eIspCmdqIfCb == E_ISP_CMDQ_IF_CB_CMDQ)
    {
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegW = LIBCAMERA_CmdqRegW;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegWM = LIBCAMERA_CmdqRegWM;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegWMaskMulti = LIBCAMERA_CmdqRegWMaskMulti;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegPollWait = LIBCAMERA_CmdqPollWait;
        pCmdDelay = LIBCAMERA_CmdqDelay;
    }
    else
    {
        if (eIspCmdqIfCb != E_ISP_CMDQ_IF_CB_BUF)
        {
            CamOsMemset(pNew, 0, sizeof(*pNew));
            pNew = NULL;
            goto next;
        }
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegW = LIBCAMERA_CmdqBufModeRegW;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegWM = LIBCAMERA_CmdqBufModeRegWM;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegWMaskMulti = LIBCAMERA_CmdqBufModeRegWMaskMulti;
        pCmdDelay = NULL;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegPollWait =
            NULL;
    }
    g_stCommonIspDev[uDevId].stIspRegCmdqIf.CmdDelay = pCmdDelay;
next:
    HalIspChangeRegCmdqIf(g_stDrvIspHnd[uDevId].hHalIspHnd, pNew);
}

void COMMON_ISP_CmdqPreSwitchMode(MS_U32 uDevId, MHAL_CMDQ_CmdqInterface_t *pstNewCmdqHnd, CommonIspCmdqIfCb_e eIspCmdqIfCb)
{
    int s32Ret;

    if (!pstNewCmdqHnd)
    {
        eIspCmdqIfCb = E_ISP_CMDQ_IF_CB_RIU;
    }
    else if (eIspCmdqIfCb == E_ISP_CMDQ_IF_CB_BUF)
    {
        s32Ret = COMMON_ISP_CmdqBuffGet(uDevId);
        if (s32Ret == -1)
        {
            ISPMID_ERR("[%s] B2C\n", __FUNCTION__);
            eIspCmdqIfCb = E_ISP_CMDQ_IF_CB_CMDQ;
        }
    }
    else if (eIspCmdqIfCb == E_ISP_CMDQ_IF_CB_RIU)
    {
        pstNewCmdqHnd = NULL;
    }
    g_stCommonIspDev[uDevId]._pstIspCurCmdqHnd = pstNewCmdqHnd;
    COMMON_ISP_CmdqChangeIfCb(uDevId, eIspCmdqIfCb);
}

void COMMON_ISP_CmdqAddWaitEvent(MS_U32 uIspDevId, IspCmdqIrqEvent_e eIrqEvent, MS_BOOL bIsClrBeforeAdd, MS_BOOL bIsRealtimeMode)
{
    HAL_ISP_HANDLE stHALISPHANDLE;
    MHAL_CMDQ_EventId_e stMHALCMDQEventIde;
    DRV_ISP_HANDLE handle;
    int s32IspCmdqTrigBusId;
    int s32IspCmdqTrigBusId2;
    u32 u32Event;

    if (g_stCommonIspDev[uIspDevId]._pstIspCurCmdqHnd)
    {
        stHALISPHANDLE = COMMON_ISP_GetHalHnd(uIspDevId);
        stMHALCMDQEventIde = HalIspGetIspCmdqTrigBusId(uIspDevId, stHALISPHANDLE, eIrqEvent);
        if (stMHALCMDQEventIde == -1)
        {
            stMHALCMDQEventIde = E_MHAL_CMDQEVE_ISP_TRIG;
        }
        handle = COMMON_ISP_GetDrvHnd(uIspDevId);
        if (bIsClrBeforeAdd)
        {
            DRV_ISP_ClrCmdqIrq(handle, eIrqEvent);
        }
        DRV_ISP_ForceCmdqIrq(handle, eIrqEvent, 0);
        DRV_ISP_MaskCmdqIrq(handle, eIrqEvent, 0);
        (*(g_stCommonIspDev[uIspDevId]._pstIspCurCmdqHnd)->MHAL_CMDQ_CmdqAddWaitEventCmd)(g_stCommonIspDev[uIspDevId]._pstIspCurCmdqHnd, stMHALCMDQEventIde);
        DRV_ISP_ForceCmdqIrq(handle, eIrqEvent, 0);
        DRV_ISP_MaskCmdqIrq(handle, eIrqEvent, 0x01);
        DRV_ISP_ClrCmdqIrq(handle, eIrqEvent);
        if ((bIsRealtimeMode != 0) &&
            ((eIrqEvent == E_ISP_CMDQ_IRQ_IDLE || (eIrqEvent == E_ISP_CMDQ_IRQ_DMA420_DONE))))
        {
            stHALISPHANDLE = COMMON_ISP_GetHalHnd(uIspDevId);
            s32IspCmdqTrigBusId = HalIspGetIspCmdqTrigBusId(uIspDevId, stHALISPHANDLE, 1);
            stHALISPHANDLE = COMMON_ISP_GetHalHnd(uIspDevId);
            s32IspCmdqTrigBusId2 = HalIspGetIspCmdqTrigBusId(uIspDevId, stHALISPHANDLE, 4);
            if (s32IspCmdqTrigBusId == s32IspCmdqTrigBusId2)
            {
                if (eIrqEvent == E_ISP_CMDQ_IRQ_IDLE)
                {
                    u32Event = 4;
                }
                else
                {
                    u32Event = 1;
                }
                DRV_ISP_MaskCmdqIrq(handle, u32Event, 0);
                return;
            }
        }
    }
}

void COMMON_ISP_MaskIspInput(MS_U32 uDevId, CommonIspChData_t *pIspChData, MS_U32 uIspPipe, MS_BOOL bMaskEn, MS_BOOL bShadowEn)
{
    MS_BOOL MVar1;
    DRV_ISP_HANDLE pvVar2;

    pvVar2 = COMMON_ISP_GetDrvHnd(uDevId);
    if (pvVar2 != (DRV_ISP_HANDLE)0x0)
    {
        if ((((pIspChData != NULL) && (MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode), MVar1 != 0)) && (MVar1 = COMMON_ISP_IsHdrDcgType(pIspChData->stHdrCfg.eHDRMode), MVar1 == 0)) || ((uIspPipe == 1 || (uIspPipe == 0xffffffff))))
            DRV_ISP_SetIspInputMask(g_stDrvIspHnd + uDevId,1,(u32)bMaskEn,(u32)bShadowEn,0);
        if (0xfffffffd < uIspPipe - 1U)
        {
            DRV_ISP_SetIspInputMask(g_stDrvIspHnd + uDevId,0,(u32)bMaskEn,(u32)bShadowEn,0);
            return;
        }
    }
}

int COMMON_ISP_AllocDmaBuffer(MS_U32 uDevId, void *ptMemAlloc, char *pName, MS_U32 nReqSize, ss_phys_addr_t *pPhysAddr, void **pVirtAddr, ss_miu_addr_t *pMiuAddr, MS_BOOL bCache)
{
    u32 uVar1;
    u32 uVar2;
    void *pvVar3;
    int iVar4;
    u64 uVar5;
    u64 nMiuAddr;

    nMiuAddr = 0;
    if (uDevId == 0)
    {
        uVar1 = (*g_stCommonIspDev[0]._stIspMemAlloc.alloc)(0,(u8 *)pName,nReqSize,&nMiuAddr);
        if (uVar1 == 0)
        {
            pvVar3 = (*g_stCommonIspDev[0]._stIspMemAlloc.map) (nMiuAddr,nReqSize,bCache);
            *pVirtAddr = pvVar3;
            if (pvVar3 != NULL)
            {
                uVar5 = nMiuAddr;
                *(u32 *)pMiuAddr = (u32)nMiuAddr;
                *(u32 *)((int)pMiuAddr + 4) = *(u32 *)((char *)&nMiuAddr + 4);
                if (ptMemAlloc == NULL)
                    uVar5 = CamOsMemMiuToPhys(nMiuAddr);
                *pPhysAddr = uVar5;
                uVar1 = IspLogGetEn();
                iVar4 = 0;
                if ((int)(uVar1 << 0x1f) < 0)
                    CamOsPrintf("[%s][0x%x][%s]Sz=0x%x , Miu=0x%llx, Virt=0x%x\n", "COMMON_ISP_AllocDmaBuffer", (u32)ptMemAlloc, pName, nReqSize, *pMiuAddr, (u32)pVirtAddr);
                goto LAB_60031ebe;
            }
            (*g_stCommonIspDev[0]._stIspMemAlloc.free)(0,nMiuAddr);
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1e) < 0)
                CamOsPrintf("[%s][0x%x] Alloc [%s] fail to map Virt=0 from Miu=0x%llx", "COMMON_ISP_AllocDmaBuffer",(u32)ptMemAlloc,pName, nMiuAddr);
        }
        else
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
                CamOsPrintf("[%s][0x%x] Failed to allocate physical memory, req size = 0x%X, err code = 0x%X\n" ,"COMMON_ISP_AllocDmaBuffer",(u32)ptMemAlloc,nReqSize,uVar1);
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] uDevId %d over COMMON_ISP_DEV_MAX %d\n","COMMON_ISP_AllocDmaBuffer",uDevId,1 );
    }
    iVar4 = -1;
LAB_60031ebe:
    return iVar4;
}

int COMMON_ISP_FreeDmaBuffer(MS_U32 uDevId, ss_miu_addr_t nMiuAddr, void *pVirt, MS_U32 nBufSize)
{
    (*g_stCommonIspDev[uDevId]._stIspMemAlloc.flush_cache)(pVirt, nBufSize);
    (*g_stCommonIspDev[uDevId]._stIspMemAlloc.unmap)(pVirt);
    (*g_stCommonIspDev[uDevId]._stIspMemAlloc.free)(uDevId, nMiuAddr);
    return 0;
}

int COMMON_ISP_CmdqReleaseBuffer(CommonIspChData_t *pIspChData)
{
    ss_miu_addr_t *pMiuAddr;
    ss_miu_addr_t nMiuAddr;
    ss_miu_addr_t stssmiuaddr;
    int s32Val;
    u32 u32IspDevId;

    u32IspDevId = pIspChData->_uIspDevId;
    if (g_stCommonIspDev[u32IspDevId].hIspCmdqBufPoolHnd)
    {
        BufPoolRelease(g_stCommonIspDev[u32IspDevId].hIspCmdqBufPoolHnd);
    }
    pMiuAddr = &g_stCommonIspDev[u32IspDevId].stIspCmdqBufPoolInfo.nMiuAddr;
    stssmiuaddr = *pMiuAddr;
    s32Val = *(int *)((int)&g_stCommonIspDev[u32IspDevId].stIspCmdqBufPoolInfo.nMiuAddr + 4);
    nMiuAddr = *pMiuAddr;
    g_stCommonIspDev[u32IspDevId].hIspCmdqBufPoolHnd = (BufPoolHandle)0;
    g_stCommonIspDev[u32IspDevId].u32IspCmdqBufPoolUnitSize = 0;
    if ((int)stssmiuaddr != 0 || s32Val != 0)
    {
        COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, nMiuAddr, g_stCommonIspDev[u32IspDevId].stIspCmdqBufPoolInfo.pVirt,
                                 g_stCommonIspDev[u32IspDevId].stIspCmdqBufPoolInfo.nBufSize);
    }
    CamOsMemset(&g_stCommonIspDev[u32IspDevId].stIspCmdqBufPoolInfo, 0, 0x28);
    CamOsPrintf(KERN_DEBUG "[%s]:%d \n", __FUNCTION__, 0x6ce);
    return 0;
}

int COMMON_ISP_3dnrReleaseBuffer(CommonIspChData_t *pIspChData, MS_BOOL bIs3Dnr, MS_BOOL bIsRot)
{
    ss_miu_addr_t *pMiuAddr;

    if (bIs3Dnr)
    {
        pMiuAddr = &pIspChData->stIsp3dnrHistBufPoolInfo.nMiuAddr;
        if ((int)*pMiuAddr != 0 ||
            *(int *)((int)&pIspChData->stIsp3dnrHistBufPoolInfo.nMiuAddr + 4) != 0)
        {
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pMiuAddr, pIspChData->stIsp3dnrHistBufPoolInfo.pVirt,
                                     pIspChData->stIsp3dnrHistBufPoolInfo.nBufSize);
        }
        CamOsMemset(&pIspChData->stIsp3dnrHistBufPoolInfo, 0, 0x28);
        pMiuAddr = &pIspChData->stIsp3dnrRefBufPoolInfo.nMiuAddr;
        if ((int)*pMiuAddr != 0 || *(int *)((int)&pIspChData->stIsp3dnrRefBufPoolInfo.nMiuAddr + 4) != 0)
        {
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pMiuAddr, pIspChData->stIsp3dnrRefBufPoolInfo.pVirt,
                                     pIspChData->stIsp3dnrRefBufPoolInfo.nBufSize);
        }
        CamOsMemset(&pIspChData->stIsp3dnrRefBufPoolInfo, 0, 0x28);
        CamOsMemset(&pIspChData->_stIspDnrCfgAttr, 0, 0x58);
        pMiuAddr = &pIspChData->stIsp3dnrMotBufPoolInfo.nMiuAddr;
        if ((int)*pMiuAddr != 0 || *(int *)((int)&pIspChData->stIsp3dnrMotBufPoolInfo.nMiuAddr + 4) != 0)
        {
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pMiuAddr, pIspChData->stIsp3dnrMotBufPoolInfo.pVirt,
                                     pIspChData->stIsp3dnrMotBufPoolInfo.nBufSize);
        }
        CamOsMemset(&pIspChData->stIsp3dnrMotBufPoolInfo, 0, 0x28);
        CamOsMemset(&pIspChData->_stIspMotCfgAttr, 0, 0x58);
    }
    if (bIsRot)
    {
        if (*(int *)((int)&pIspChData->stIspRotBufPoolInfo.nMiuAddr + 4) != 0 ||
            (int)pIspChData->stIspRotBufPoolInfo.nMiuAddr != 0)
        {
            DRV_ISP_RotReleaseBufSize(&pIspChData->_stIspRotCfgParam);
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, pIspChData->stIspRotBufPoolInfo.nMiuAddr,
                                     pIspChData->stIspRotBufPoolInfo.pVirt, pIspChData->stIspRotBufPoolInfo.nBufSize);
        }
        CamOsMemset(&pIspChData->stIspRotBufPoolInfo, 0, 0x28);
        CamOsMemset(&pIspChData->_stIspRotCfgAttr, 0, 0x38);
        CamOsMemset(&pIspChData->_stIspRotCfgParam, 0, 0x58);
    }
    return 0;
}

int CameraIspAlgo_FPN_AllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, u32 nWidth, u32 nHeight)
{
    return 0;
}

int COMMON_ISP_WdrReleaseBuffer(CommonIspChData_t *pIspChData)
{
    ss_miu_addr_t *psVar1;

    if (pIspChData->hHwWdrBufPoolHandler != NULL)
    {
        BufPoolRelease(pIspChData->hHwWdrBufPoolHandler);
        pIspChData->hHwWdrBufPoolHandler = (BufPoolHandle)0x0;
    }
    psVar1 = &pIspChData->stIspWdrBufPoolInfo.nMiuAddr;
    if ((int)*psVar1 != 0 || *(int *)((int)&pIspChData->stIspWdrBufPoolInfo.nMiuAddr + 4) != 0)
        COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId,*psVar1,pIspChData->stIspWdrBufPoolInfo.pVirt, pIspChData->stIspWdrBufPoolInfo.nBufSize);
    CamOsMemset(&pIspChData->stIspWdrBufPoolInfo,0,0x28);
    if (pIspChData->hHwWdrSmaBufPoolHandler != NULL)
    {
        BufPoolRelease(pIspChData->hHwWdrSmaBufPoolHandler);
        pIspChData->hHwWdrSmaBufPoolHandler = (BufPoolHandle)0x0;
    }
    psVar1 = &pIspChData->stIspWdrSmaBufPoolInfo.nMiuAddr;
    if ((int)*psVar1 != 0 || *(int *)((int)&pIspChData->stIspWdrSmaBufPoolInfo.nMiuAddr + 4) != 0)
        COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId,*psVar1,pIspChData->stIspWdrSmaBufPoolInfo.pVirt, pIspChData->stIspWdrSmaBufPoolInfo.nBufSize);
    CamOsMemset(&pIspChData->stIspWdrSmaBufPoolInfo,0,0x28);
    return 0;
}

int COMMON_ISP_WdrAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    char *pcVar4;
    BufPool_t *Handle;
    BufHandle pvVar5;
    BufPoolHandle pvVar6;
    u32 nReqSize;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    MS_U32 MVar7;
    u32 uVar8;
    u32 local_60;
    void *pVirtAddr;
    ss_phys_addr_t nPhysAddr;
    ss_miu_addr_t nMiuAddr;
    char strName[16];

    nPhysAddr = 0;
    nMiuAddr = 0;
    pVirtAddr = NULL;
    if (pIspChData->stIspWdrBufPoolInfo.nMiuAddr != 0)
        return 0;
    ptMemAlloc = NULL;
    if ((pstCommonIspChnRes->stMhalIspAlloc.alloc != NULL) && (ptMemAlloc = NULL, pstCommonIspChnRes->stMhalIspAlloc.free != NULL))
        ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
    if (pIspChData->hHwWdrBufPoolHandler != (BufPoolHandle)0x0)
        return -1;
    MVar1 = HalIspIsModuleAfterRot(E_ISP_MODULE_WDR);
    MVar7 = u32InWidth;
    local_60 = u32InHeight;
    if (((MVar1 != 0) && (MVar1 = COMMON_ISP_IsRotMode(pstCommonIspChnRes->stMhalIspRotCfg.enRotType), MVar1 != 0) ) && (-1 < (int)(u32AllocFailStatus << 0x1d)))
    {
        MVar7 = u32InHeight;
        local_60 = u32InWidth;
    }
    uVar2 = DRV_ISP_WdrGetBigBufSize();
    MVar1 = COMMON_ISP_IsSync3aMode(pIspChData->eSync3aGroupId);
    if (MVar1 == 0)
    {
        uVar8 = 1;
    }
    else
        uVar8 = 3;
    nReqSize = uVar8 * uVar2;
    if (nReqSize != 0)
    {
        iVar3 = CamOsStrlen("ISP0_WDR0");
        CamOsStrncpy(strName,"ISP0_WDR0",iVar3 + 1);
        iVar3 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,nReqSize,&nPhysAddr,&pVirtAddr, &nMiuAddr,1);
        if (iVar3 == -1)
        {
            COMMON_ISP_WdrReleaseBuffer(pIspChData);
            uVar8 = IspLogGetEn();
            if (-1 < (int)(uVar8 << 0x1e))
                return -1;
            pcVar4 = "Failed to allocate WDR physical memory, req size = 0x%X\n";
            goto LAB_6003296e;
        }
        CamOsMemset(pVirtAddr,0,nReqSize);
        pIspChData->stIspWdrBufPoolInfo.nPhysAddr = nPhysAddr;
        pIspChData->stIspWdrBufPoolInfo.nMiuAddr = nMiuAddr;
        pIspChData->stIspWdrBufPoolInfo.pVirt = pVirtAddr;
        pIspChData->stIspWdrBufPoolInfo.nHeight = local_60;
        pIspChData->stIspWdrBufPoolInfo.nPitch = MVar7;
        pIspChData->stIspWdrBufPoolInfo.nBufSize = nReqSize;
        pIspChData->stIspWdrBufPoolInfo.nWidth = MVar7;
        Handle = BufPoolInit(uVar8,uVar2,nPhysAddr,pVirtAddr, nMiuAddr);
        pIspChData->hHwWdrBufPoolHandler = Handle;
        if (Handle == NULL)
        {
            uVar8 = IspLogGetEn();
            if (-1 < (int)(uVar8 << 0x1e))
                return -1;
            pcVar4 = "[%s] WDR BufPoolInit fail!!\n";
            goto LAB_600329d8;
        }
        pvVar5 = BufPoolGet(Handle);
        pIspChData->hWdrBufHndOutput[0] = pvVar5;
        MVar1 = COMMON_ISP_IsSync3aMode(pIspChData->eSync3aGroupId);
        if (MVar1 != 0)
        {
            pvVar5 = BufPoolGet(pIspChData->hHwWdrBufPoolHandler);
            pIspChData->hWdrBufHndOutput[1] = pvVar5;
            MVar1 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (MVar1 == 0)
            {
                pIspChData->hWdrBufHndOutput[2] = pIspChData->hWdrBufHndOutput[0];
            }
            else
            {
                pvVar5 = BufPoolGet(pIspChData->hHwWdrBufPoolHandler);
                pIspChData->hWdrBufHndOutput[2] = pvVar5;
            }
        }
    }
    uVar2 = DRV_ISP_WdrGetSmallBufSize();
    MVar1 = COMMON_ISP_IsSync3aMode(pIspChData->eSync3aGroupId);
    if (MVar1 == 0)
    {
        uVar8 = 1;
    }
    else
        uVar8 = 3;
    nReqSize = uVar8 * uVar2;
    if (nReqSize == 0)
        return 0;
    iVar3 = CamOsStrlen("ISP0_WDR_SMA");
    CamOsStrncpy(strName,"ISP0_WDR_SMA",iVar3 + 1);
    iVar3 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,nReqSize,&nPhysAddr,&pVirtAddr, &nMiuAddr,1);
    if (iVar3 != -1)
    {
        CamOsMemset(pVirtAddr,0,nReqSize);
        pIspChData->stIspWdrSmaBufPoolInfo.nMiuAddr = nMiuAddr;
        pIspChData->stIspWdrSmaBufPoolInfo.nPhysAddr = nPhysAddr;
        pIspChData->stIspWdrSmaBufPoolInfo.nHeight = local_60;
        pIspChData->stIspWdrSmaBufPoolInfo.nPitch = MVar7;
        pIspChData->stIspWdrSmaBufPoolInfo.pVirt = pVirtAddr;
        pIspChData->stIspWdrSmaBufPoolInfo.nBufSize = nReqSize;
        pIspChData->stIspWdrSmaBufPoolInfo.nWidth = MVar7;
        pvVar6 = BufPoolInit(uVar8,uVar2,nPhysAddr,pVirtAddr, nMiuAddr);
        pIspChData->hHwWdrSmaBufPoolHandler = pvVar6;
        uVar8 = IspLogGetEn();
        if ((int)(uVar8 << 0x1f) < 0)
            CamOsPrintf("[%s] physaddr: %llx  , miuaddr: %llx\n","COMMON_ISP_WdrAllocateBuffer", nPhysAddr, nMiuAddr);
        if (pIspChData->hHwWdrSmaBufPoolHandler != NULL)
        {
            pvVar5 = BufPoolGet(pIspChData->hHwWdrSmaBufPoolHandler);
            pIspChData->hWdrSmaBufHndOutput[0] = pvVar5;
            MVar1 = COMMON_ISP_IsSync3aMode(pIspChData->eSync3aGroupId);
            if (MVar1 == 0)
                return 0;
            pvVar5 = BufPoolGet(pIspChData->hHwWdrSmaBufPoolHandler);
            pIspChData->hWdrSmaBufHndOutput[1] = pvVar5;
            MVar1 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (MVar1 != 0)
            {
                pvVar5 = BufPoolGet(pIspChData->hHwWdrSmaBufPoolHandler);
                pIspChData->hWdrSmaBufHndOutput[2] = pvVar5;
                return 0;
            }
            pIspChData->hWdrSmaBufHndOutput[2] = pIspChData->hWdrSmaBufHndOutput[0];
            return 0;
        }
        uVar8 = IspLogGetEn();
        if (-1 < (int)(uVar8 << 0x1e))
            return -1;
        pcVar4 = "[%s] WDR Small BufPoolInit fail!!\n";
    LAB_600329d8:
        CamOsPrintf(pcVar4,"COMMON_ISP_WdrAllocateBuffer");
        return -1;
    }
    COMMON_ISP_WdrReleaseBuffer(pIspChData);
    uVar8 = IspLogGetEn();
    if (-1 < (int)(uVar8 << 0x1e))
        return -1;
    pcVar4 = "Failed to allocate WDR SMA physical memory, req size = 0x%X\n";
LAB_6003296e:
    CamOsPrintf(pcVar4,nReqSize);
    return -1;
}

int COMMON_ISP_StatsReleaseBuffer(CommonIspChData_t *pIspChData)
{
    ss_miu_addr_t *pMiuAddr;
    int s32Val;

    if (!pIspChData)
    {
        s32Val = -1;
    }
    else
    {
        if (pIspChData->hIspStatsBufPoolHnd)
        {
            BufPoolRelease(pIspChData->hIspStatsBufPoolHnd);
        }
        pIspChData->hIspStatsBufPoolHnd = (BufPoolHandle)0;
        pIspChData->hIspStatsBufWorkingHnd = (BufHandle)0;
        pMiuAddr = &pIspChData->stIspStatsBufPoolInfo.nMiuAddr;
        if ((int)*pMiuAddr != 0 || *(int *)((int)&pIspChData->stIspStatsBufPoolInfo.nMiuAddr + 4) != 0)
        {
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pMiuAddr, pIspChData->stIspStatsBufPoolInfo.pVirt,
                                     pIspChData->stIspStatsBufPoolInfo.nBufSize);
        }
        CamOsMemset(&pIspChData->stIspStatsBufPoolInfo, 0, 0x28);
        s32Val = 0;
    }
    return s32Val;
}

int COMMON_ISP_HdrPipeReleaseBuffer(CommonIspChData_t *pIspChData)
{
    ss_miu_addr_t *psVar1;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    psVar1 = &g_stCommonIspDev[uDevId].stIspHdrBufPoolInfo.nMiuAddr;
    if ((int)*psVar1 != 0 || *(int *)((int)&g_stCommonIspDev[uDevId].stIspHdrBufPoolInfo.nMiuAddr + 4) != 0)
        COMMON_ISP_FreeDmaBuffer(uDevId,*psVar1,g_stCommonIspDev[uDevId].stIspHdrBufPoolInfo.pVirt, g_stCommonIspDev[uDevId].stIspHdrBufPoolInfo.nBufSize);
    CamOsMemset(&g_stCommonIspDev[uDevId].stIspHdrBufPoolInfo,0,0x28);
    return 0;
}

int COMMON_ISP_HdrPipeAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    MS_BOOL MVar1;
    u32 uVar2;
    u32 uVar3;
    u32 b;
    int iVar4;
    MI_ISP_HDRType_e eHdrType;
    MI_SYS_DataPrecision_e MVar5;
    u32 a;
    u32 nDevId;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    MS_U32 MVar6;
    void *pVirtAddr;
    ss_phys_addr_t nPhysAddr;
    ss_miu_addr_t nMiuAddr;
    char strName[9];

    nPhysAddr = 0;
    nMiuAddr = 0;
    nDevId = pstCommonIspChnRes->u32MhalDevId;
    pVirtAddr = NULL;
    strncpy(strName,"HDR0_BUF",9);
    if (g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nMiuAddr == 0)
    {
        ptMemAlloc = NULL;
        if ((pstCommonIspChnRes->stMhalIspAlloc.alloc != NULL) && (ptMemAlloc = NULL, pstCommonIspChnRes->stMhalIspAlloc.free != NULL))
            ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
        MVar1 = HalIspIsModuleAfterRot(E_ISP_MODULE_HDR);
        MVar6 = u32InHeight;
        if (((MVar1 != 0) && (MVar1 = COMMON_ISP_IsRotMode(pstCommonIspChnRes->stMhalIspRotCfg.enRotType), MVar1 != 0)) && (-1 < (int)(u32AllocFailStatus << 0x1d)))
        {
            MVar6 = u32InWidth;
            u32InWidth = u32InHeight;
        }
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("[%s] eInput=%d, Hdr=%d, Data=%d\n","COMMON_ISP_HdrPipeAllocateBuffer", pstCommonIspChnRes->stMhalIspInputCfg.eInput, pstCommonIspChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode, pstCommonIspChnRes->stMhalIspInputCfg.eDataPrecision);
        MVar1 = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
        if (MVar1 == 0)
            return 0;
        eHdrType = pstCommonIspChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode;
        MVar1 = COMMON_ISP_IsHdrType(eHdrType);
        if (MVar1 == 0)
            return 0;
        MVar1 = COMMON_ISP_IsHdrDcgType(eHdrType);
        if (MVar1 != 0)
            return 0;
        uVar3 = LIBCAMERA_IspMidGetHdrRingDivider(nDevId);
        if (uVar3 == 0)
        {
            g_stCommonIspDev[nDevId].u32IspHdrRingHeight = 0;
            uVar2 = MVar6;
        }
        else
        {
            uVar3 = LIBCAMERA_IspMidGetHdrRingDivider(nDevId);
            b = LIBCAMERA_IspMidGetHdrRingDivider(nDevId);
            uVar2 = ((u32)((MVar6 - 1) + uVar3) / (u32)(b));
            g_stCommonIspDev[nDevId].u32IspHdrRingHeight = uVar2;
        }
        MVar5 = pstCommonIspChnRes->stMhalIspInputCfg.eDataPrecision;
        if (MVar5 < E_MI_SYS_DATA_PRECISION_14BPP)
        {
            a = uVar2 * ((u32InWidth + 0xf) & 0xfffffff0);
        }
        else
        {
            if (MVar5 != E_MI_SYS_DATA_PRECISION_16BPP)
            {
                uVar2 = IspLogGetEn();
                if (-1 < (int)(uVar2 << 0x1e))
                    return -1;
                CamOsPrintf("[%s] DataPrecision error!! DataPrecision: %d\n", "COMMON_ISP_HdrPipeAllocateBuffer", pstCommonIspChnRes->stMhalIspInputCfg.eDataPrecision);
                return -1;
            }
            a = uVar2 * ((u32InWidth + 7) >> 3) * 0x10;
        }
        if (a != 0)
        {
            uVar2 = ((u32)(a) / (u32)(uVar2));
            g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nPitch = uVar2;
            iVar4 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,a,&nPhysAddr,&pVirtAddr,&nMiuAddr ,0);
            if (iVar4 == -1)
            {
                COMMON_ISP_HdrPipeReleaseBuffer(pIspChData);
                uVar2 = IspLogGetEn();
                if (-1 < (int)(uVar2 << 0x1e))
                    return -1;
                CamOsPrintf("Failed to allocate HDR physical memory, req size = 0x%X\n",a);
                return -1;
            }
            g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nBufSize = a;
            g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nWidth = u32InWidth;
            g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nHeight = MVar6;
            g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.pVirt = pVirtAddr;
            *(u32 *)&g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nPhysAddr = (u32)nPhysAddr ;
            *(u32 *)((int)&g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nPhysAddr + 4) = *(u32 *)((char *)&nPhysAddr + 4);
            g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nMiuAddr = nMiuAddr;
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1f) < 0)
                CamOsPrintf("[%s] W=%d, H=%d\n","COMMON_ISP_HdrPipeAllocateBuffer", g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nWidth, g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nHeight);
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1f) < 0)
                CamOsPrintf("[%s] Pitch=%d, Size=%d\n","COMMON_ISP_HdrPipeAllocateBuffer", g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nPitch, g_stCommonIspDev[nDevId].stIspHdrBufPoolInfo.nBufSize);
        }
    }
    return 0;
}

int COMMON_ISP_MloadInit(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData)
{
    MS_BOOL bIsRealtimeMode;
    MloadMemAllocator_t *ptMemAllocator;
    MLOAD_HANDLE handle;
    int s32Ret;

    ptMemAllocator = NULL;
    if ((pstCommonIspChnRes->stMhalIspAlloc.alloc != NULL) &&
        (ptMemAllocator = NULL,
         pstCommonIspChnRes->stMhalIspAlloc.free != NULL))
    {
        ptMemAllocator = (MloadMemAllocator_t *)&pstCommonIspChnRes->stMhalIspAlloc;
    }
    IspMLoadSetMemAllocator(ptMemAllocator);
    if (pIspChData->_hIspMloadHnd == (MLOAD_HANDLE)0)
    {
        handle = IspMLoadInit(pstCommonIspChnRes->u32MhalDevId);
        pIspChData->_hIspMloadHnd = handle;
        if (handle == (MLOAD_HANDLE)0)
        {
            ISPMID_ERR("Mload IspMLoadInit FAIL.\n");
            return -1;
        }
        bIsRealtimeMode = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR, pstCommonIspChnRes->stMhalIspInputCfg.eInput);
        if (bIsRealtimeMode)
        {
            s32Ret = IspMLoadNextFrame(handle);
            pIspChData->_nIspMloadBufId = s32Ret;
            if (s32Ret == -1)
            {
                if (!(IspLogGetEn() & 2))
                {
                    return -1;
                }
                CamOsPrintf("Mload out of memory.\n");
                return -1;
            }
        }
    }
    return 0;
}

int COMMON_ISP_MloadDeInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    int iToFreeFrameIndex;

    if (!pIspChData)
    {
        return -1;
    }
    bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (!bVal)
    {
        iToFreeFrameIndex = 8;
    }
    else
    {
        iToFreeFrameIndex = pIspChData->_nIspMloadBufId;
        if (iToFreeFrameIndex < 0)
            goto next;
    }
    IspMLoadFreeFrame(pIspChData->_hIspMloadHnd, iToFreeFrameIndex);
next:
    IspMLoadDeInit(pIspChData->_hIspMloadHnd);
    pIspChData->_hIspMloadHnd = (MLOAD_HANDLE)0;
    return 0;
}

void COMMON_ISP_IqSizeInit(CommonIspChData_t *pIspChData)
{
    MS_CAM_MIRRORFLIPTYPE tMirrorFlipType;

    switch (pIspChData->_eIspRotationType)
    {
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
        default:
            tMirrorFlipType.eMirrorFlip = CAMSENSOR_M0F0R0;
    }
    DrvAlgo_IF_IQ_SetMirrorFlip(pIspChData->tIq[pIspChData->_uIspIqActIndex].hIq,&tMirrorFlipType);
}

void COMMON_ISP_3aIqConfig(CommonIspChData_t *pIspChData)
{
    MS_BOOL bIsRotMode;
    MS_BOOL bIsGamma16to12;
    DRV_ISP_HANDLE stDrvHnd;
    HAL_ISP_HANDLE stHALISPHANDLE;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDrvHnd = COMMON_ISP_GetDrvHnd(uDevId);
    if ((stDrvHnd != (DRV_ISP_HANDLE)0) &&
        (stHALISPHANDLE = COMMON_ISP_GetHalHnd(uDevId), stHALISPHANDLE != (HAL_ISP_HANDLE)0))
    {
        bIsRotMode = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
        HalIspIqInitCfgCameraOpen(g_stDrvIspHnd[uDevId].hHalIspHnd, pIspChData->_stIspCfgAttr.u16IQWidth,
                                  pIspChData->_stIspCfgAttr.u16IQHeight, bIsRotMode);
        DRV_ISP_3aStatisticConfig(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->_stIspCfgAttr);
        bIsGamma16to12 = COMMON_ISP_IsGamma16to12(pIspChData->_eIspRunMode, pIspChData->stHdrCfg.eHDRMode,
                                        pIspChData->_eIspOpenPixelFmtDomain);
        HalIspGamma16to12Enable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 0, bIsGamma16to12);
        bIsGamma16to12 = COMMON_ISP_IsGamma16to12(pIspChData->_eIspRunMode, pIspChData->stHdrCfg.eHDRMode,
                                        pIspChData->_eIspOpenPixelFmtDomain);
        HalIspGamma16to12Enable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 1, bIsGamma16to12);
        return;
    }
}

void COMMON_ISP_SwitchIqIndex(CommonIspChData_t *pIspChData)
{
    u32 uVar1;
    u16 *puVar2;
    u64 uVar3;

    uVar3 = (((u64)((u32)(pIspChData->_uIspIqActIndex + 1) % (u32)(3)) << 32) | ((u32)(pIspChData->_uIspIqActIndex + 1) / (u32)(3)));
    uVar1 = (u32)(uVar3 >> 0x20);
    pIspChData->_uIspIqActIndex = uVar1;
    if (uVar1 == 0)
    {
        puVar2 = pIspChData->tIq[1].tIqOutput.tMload.Shd.i6d_gm12to10 + 0x398;
    }
    else
        puVar2 = (u16 *)((uVar1 - 1) * 0x8900 + (int)pIspChData);
    CamOsMemcpy(pIspChData->tIq + uVar1,puVar2 + 0xd8,0x8900);
}

void COMMON_ISP_SyncIqShdPerFrame(CommonIspChData_t *pIspChData)
{
    CamOsMemcpy(pIspChData->tIqShdPerFrame + pIspChData->_uIspIqPerFrameActIndex,
                &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tIsp.ShdPerFrame, 0x11c4);
    CamOsMemcpy(pIspChData->tIqMloadPerFrame + pIspChData->_uIspIqPerFrameActIndex,
                &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tMload, 0x30d0);
}

void CameraISP_UpdateIqDirtyShd(CommonIspChData_t *pChData)
{
    u32 u32IspIqActIndex;
    DrvMloadShd_t *dest;

    u32IspIqActIndex = pChData->_uIspIqActIndex;
    CamOsMemcpy(pChData->tIq[u32IspIqActIndex].tIqOutput.tIsp.dirtyShd,
                pChData->tIq[u32IspIqActIndex].tIqOutput.tIsp.dirty, 0x3e);
    dest = &pChData->tIq[u32IspIqActIndex].tIqOutput.tMload;
    CamOsMemcpy(dest, dest, 0);
    CamOsMemcpy(pChData->tIq[u32IspIqActIndex].tIqOutput.tMload.dirtyShd,
                pChData->tIq[u32IspIqActIndex].tIqOutput.tMload.dirty, 0x9);
}

int COMMON_ISP_ProcFrameIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState)
{
    u64 uVar1;
    u8 bVar2;
    MS_BOOL MVar3;
    u8 uVar4;
    MS_U32 MVar5;
    HAL_ISP_HANDLE pvVar6;
    int iVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    u32 u32IspAeOutputParamFrameDiff;
    u32 u32IspShadowFrmCntDiff;
    MI_BOOL bVar12;
    MS_U64 MVar13;
    u64 uVar14;
    u64 uFrameID;
    u32 local_38;
    u32 local_34;

    if (eIspRunState == E_ISP_STATE_EXEC_SENSOR)
    {
        uVar11 = 0x10;
    }
    else if (eIspRunState < (E_ISP_STATE_EXEC_SENSOR|E_ISP_STATE_INIT))
    {
        if (eIspRunState == E_ISP_STATE_INIT)
        {
            MVar3 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (MVar3 == 0)
            {
                uVar11 = 10;
            }
            else
                uVar11 = 0xaa;
            if ((int)(g_nIspDbgSkipFuncFlag << 0x1b) < 0)
            {
                if (MVar3 == 0)
                {
                    uVar11 = uVar11 | 1;
                }
                else
                    uVar11 = uVar11 | 0x11;
            }
        }
        else if (eIspRunState == E_ISP_STATE_RUNTIME)
        {
            MVar3 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (MVar3 == 0)
            {
                uVar11 = 0xa0;
            }
            else
                uVar11 = 0xe0;
        }
        else
        {
        LAB_600334b8:
            uVar11 = 0;
        }
    }
    else if (eIspRunState == E_ISP_STATE_SET_AE)
    {
        uVar4 = COMMON_ISP_IsBypassSensorSetting(pIspChData);
        uVar11 = (u32)(uVar4 == 0);
        MVar3 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (MVar3 != 0)
            uVar11 = uVar11 | 0x10;
    }
    else
    {
        if (eIspRunState != E_ISP_STATE_SET_AWB)
            goto LAB_600334b8;
        if (pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE)
        {
            uVar11 = 0xa0;
        }
        else
            uVar11 = 0;
        MVar3 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (MVar3 == 0)
        {
            uVar11 = uVar11 | 10;
        }
        else
            uVar11 = uVar11 | 0xe;
    }
    if ((pIspChData->_uIspCtrlFlag & 0x33) != 0)
        COMMON_ISP_UpdateIQ(pIspChData,eIspRunState);
    uVar1 = pIspChData->_u64IspFrameCount;
    uVar9 = pIspChData->stIsp3aFrameCntInfo.nIsp3aFramePeriodTotal;
    bVar2 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
    local_34 = (u32)bVar2;
    if (local_34 != 0)
    {
        MVar5 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
        local_34 = MVar5 & 0xff;
    }
    MVar3 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (MVar3 != 0)
    {
        uFrameID = pIspChData->_u64IspFrameCount;
        if ((eIspRunState == E_ISP_STATE_INIT) || (pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE))
        {
            u32IspAeOutputParamFrameDiff = 0;
            u32IspShadowFrmCntDiff = 0;
            local_38 = 0;
        }
        else
        {
            local_38 = pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffIspGain;
            u32IspShadowFrmCntDiff = pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffApplyIq;
            u32IspAeOutputParamFrameDiff = 0;
            uFrameID = pIspChData->_u64IspFrameCount;
        }
        goto LAB_60033522;
    }
    MVar5 = pIspChData->_uIspSensorBindId;
    if ((uVar11 & 0xf) != 0)
    {
        MVar3 = COMMON_ISP_SensorBindExist(MVar5);
        if ((MVar3 == 0) || (pIspChData->_bIspInject3aProc != 0))
        {
            bVar12 = eIspRunState == E_ISP_STATE_INIT;
            pIspChData->_uIspCurSensorFID = 0;
            pIspChData->_uIspLastSensorFID = 0;
            if (bVar12)
            {
                u32IspShadowFrmCntDiff = 0;
            }
            else
                u32IspShadowFrmCntDiff = (u32)pIspChData->_bIspInject3aProc;
            uVar11 = uVar11 & 0xffffffee;
            if (!bVar12)
                u32IspShadowFrmCntDiff = __builtin_clz(u32IspShadowFrmCntDiff);
            uFrameID = pIspChData->_u64IspFrameCount;
            if (!bVar12)
                u32IspShadowFrmCntDiff = u32IspShadowFrmCntDiff >> 5;
            u32IspAeOutputParamFrameDiff = (u32)(pIspChData->_bIspInject3aProc == 0);
            local_38 = u32IspShadowFrmCntDiff;
        }
        else
        {
            MVar13 = COMMON_ISP_GetSensorFrmCnt(pIspChData);
            pIspChData->_uIspCurSensorFID = MVar13;
            pIspChData->_uIspLastSensorFID = MVar13;
            if (eIspRunState == E_ISP_STATE_INIT)
            {
                local_38 = 1;
            }
            else
            {
                uVar10 = pIspChData->_stIspSnrInfo.nAEGainDelay;
                uVar8 = pIspChData->_stIspSnrInfo.nAEShutterDelay;
                if (uVar10 < uVar8)
                    uVar10 = uVar8;
                local_38 = uVar10 + 1;
            }
            uFrameID = MVar13 + 1;
            u32IspAeOutputParamFrameDiff = 0;
            u32IspShadowFrmCntDiff = 1;
        }
        if (eIspRunState == E_ISP_STATE_INIT)
            uFrameID = 1;
        uVar14 = (((u64)((u32)((u32)uVar1) % (u32)(uVar9)) << 32) | ((u32)((u32)uVar1) / (u32)(uVar9)));
        if ((1 << ((u32)(uVar14 >> 0x20) & 0xff) & pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAe) == 0)
            uVar11 = uVar11 & 0xfffffff2;
        goto LAB_60033522;
    }
    u32IspShadowFrmCntDiff = 0;
    if (eIspRunState == E_ISP_STATE_EXEC_SENSOR)
    {
        MVar3 = COMMON_ISP_SensorBindExist(MVar5);
        if ((MVar3 == 0) || (pIspChData->_bIspInject3aProc != 0))
        {
        LAB_6003388e:
            u32IspAeOutputParamFrameDiff = 0;
            uFrameID = pIspChData->_u64IspFrameCount;
            local_38 = 0;
            goto LAB_60033522;
        }
        uFrameID = COMMON_ISP_GetSensorFrmCnt(pIspChData);
    }
    else
    {
        MVar3 = COMMON_ISP_SensorBindExist(MVar5);
        if ((MVar3 == 0) || (pIspChData->_bIspInject3aProc != 0))
            goto LAB_6003388e;
        uFrameID = pIspChData->_u64IspMetaInfo;
    }
    u32IspAeOutputParamFrameDiff = 0;
    local_38 = 0;
LAB_60033522:
    if ((((int)(uVar11 << 0x1f) < 0) && ((int)(pIspChData->_uIspCtrlFlag << 0x1b) < 0)) && (pIspChData->tAe.tAeOutput.Change != 0))
        LIBCAMERA_IspWqAddSensorShutterGain(local_34,pIspChData,uFrameID, pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffSnrShutter, pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffSnrGain);
    if ((((uVar11 & 10) != 0) && ((pIspChData->_uIspCtrlFlag & 0x30) != 0)) && (((int)(uVar11 << 0x1c) < 0 && (LIBCAMERA_IspWqAddDGain(pIspChData->_uIspChnId,pIspChData,uFrameID,local_38,1), (int)(pIspChData->_uIspCtrlFlag << 0x1b) < 0))))
        LIBCAMERA_AddHdrRatioWorkQueue(pIspChData->_uIspChnId,pIspChData,uFrameID,local_38);
    if ((((int)(uVar11 << 0x1e) < 0) && ((pIspChData->_uIspCtrlFlag & 3) != 0)) && (pIspChData->IqNE0.dummy2 != 0xdb))
        LIBCAMERA_IspWqAddIqShadow(pIspChData->_uIspChnId,pIspChData,uFrameID,u32IspShadowFrmCntDiff,1);
    if (((int)(uVar11 << 0x1d) < 0) && ((int)(pIspChData->_uIspCtrlFlag << 0x1b) < 0))
    {
        uVar9 = (u32)pIspChData->_u64IspFrameCount;
        LIBCAMERA_IspWqAddAeOutputParam(pIspChData->_uIspChnId,pIspChData, (((u64)(u32)(*(int *)((int)&pIspChData->_u64IspFrameCount + 4) + (u32)(0xfffffffe < uVar9)) << 32) | (u32)(uVar9 + 1)),u32IspAeOutputParamFrameDiff);
    }
    pvVar6 = COMMON_ISP_GetHalHnd(pIspChData->_uIspDevId);
    if (pvVar6 == (HAL_ISP_HANDLE)0x0)
    {
        iVar7 = -1;
    }
    else
    {
        if (((int)(uVar11 << 0x1b) < 0) && (((int)(pIspChData->_uIspCtrlFlag << 0x1b) < 0 || (MVar3 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId), MVar3 == 0))))
        {
            IspMidWorkExecute(&pIspChData->_stIspIqWQ,uFrameID,ISPMID_WORK_PARAM_TYPE_SENSOR,1,0);
            COMMON_ISP_SetSensorAeNotify(local_34,pIspChData);
        }
        if ((uVar11 & 0xa0) != 0)
        {
            pIspChData->nIspApplyIqResultFS = -1;
            IspMidWorkExecute(&pIspChData->_stIspIqWQ,uFrameID,ISPMID_WORK_PARAM_TYPE_3A,1,0);
            if (pIspChData->nIspApplyIqResultFS != 0)
            {
                pIspChData->u32ApplyIQFsLostCnt = pIspChData->u32ApplyIQFsLostCnt + 1;
                LIBCAMERA_CameraIspApplyIq(g_stCommonIspDev + pIspChData->_uIspDevId,pIspChData->_uIspChnId,1, pIspChData->_uIspIqActIndex,pIspChData->_uIspIqPerFrameActIndex);
            }
            pIspChData->nIspApplyDgainResult = -1;
            IspMidWorkExecute(&pIspChData->_stIspIqWQ,uFrameID,ISPMID_WORK_PARAM_TYPE_DGAIN,1,0);
            if (pIspChData->nIspApplyDgainResult != 0)
            {
                pIspChData->u32ApplyDGainLostCnt = pIspChData->u32ApplyDGainLostCnt + 1;
                LIBCAMERA_CameraIspApplyLastDGain(pIspChData->_uIspChnId,pIspChData,1);
            }
            DRV_ISP_ApplyAwbGain(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tIsp.Shd.wbg,10);
            if ((int)(g_nIspDbgSkipFuncFlag << 0x16) < 0)
                COMMON_ISP_ApplyBypassMode(pIspChData,1);
        }
        iVar7 = 0;
        if ((uVar11 & 0x40) != 0)
        {
            IspMidWorkExecute(&pIspChData->_stIspIqWQ,pIspChData->_u64IspFrameCount, ISPMID_WORK_PARAM_TYPE_AE_OUTPUT,1,0);
            iVar7 = 0;
        }
    }
    return iVar7;
}

void COMMON_ISP_WdrInit(CommonIspChData_t *pIspChData, ss_miu_addr_t nWdr0Addr, ss_miu_addr_t nWdr1Addr)
{
    u8 bVar1;
    DRV_ISP_HANDLE pvVar2;
    u32 uVar3;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    pvVar2 = COMMON_ISP_GetDrvHnd(uDevId);
    if ((pvVar2 != (DRV_ISP_HANDLE)0x0) && (nWdr0Addr != 0))
    {
        bVar1 = COMMON_ISP_IsBayer(eCameraPixelFmtDomain_Invalid,pIspChData);
        DRV_ISP_WdrClkEnable(g_stDrvIspHnd + uDevId,(u32)bVar1);
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDR,NULL);
        DRV_ISP_WdrSetBigBaseAddr(g_stDrvIspHnd + pIspChData->_uIspDevId,nWdr0Addr);
        if (nWdr1Addr != 0)
        {
            DRV_ISP_WdrSetSmallBaseAddr(g_stDrvIspHnd + pIspChData->_uIspDevId,nWdr1Addr);
            DRV_ISP_WdrSetLocalSizeEX(g_stDrvIspHnd + pIspChData->_uIspDevId,pIspChData->_stIspCfgAttr.u16IQWidth, pIspChData->_stIspCfgAttr.u16IQHeight,3,3);
            DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDR,NULL);
            return;
        }
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] WDR SMA Addr is NULL.\n","COMMON_ISP_WdrInit");
            return;
        }
    }
}

void COMMON_ISP_WdrDeInit(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE pvVar1;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    pvVar1 = COMMON_ISP_GetDrvHnd(uDevId);
    if (pvVar1 != (DRV_ISP_HANDLE)0x0)
    {
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + uDevId,E_ISP_MODULE_WDR,NULL);
        DRV_ISP_WdrSetBigBaseAddr(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
        DRV_ISP_WdrSetSmallBaseAddr(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
        DRV_ISP_WdrSetLocalSizeEX(g_stDrvIspHnd + pIspChData->_uIspDevId,0,0,3,3);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDR,NULL);
        return;
    }
}

void COMMON_ISP_WdrUpdate(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    DRV_ISP_HANDLE stDrvHnd;

    stDrvHnd = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (((stDrvHnd != (DRV_ISP_HANDLE)0) && (pIspChData->_u32IspPipeAction & 1)) &&
        (bVal = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid, pIspChData), bVal == 0))
    {
        ISPMID_DBG("Ch:%d FC:%d WDR_1st_frame\n", pIspChData->_uIspChnId, (int)pIspChData->_u64IspFrameCount);
        DRV_ISP_WdrTrigger1stFrame(g_stDrvIspHnd + pIspChData->_uIspDevId);
        return;
    }
}

void COMMON_ISP_HdrPipeInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    DRV_ISP_HANDLE pvVar2;
    u32 uVar3;
    u32 uVar4;
    char *pcVar5;
    IspRunMode_e eMode;
    MS_U32 uDevId;
    CameraRawFetchCfg_t tRawFetchCfg;
    CameraRawStoreCfg_t tRawStoreCfg;

    uDevId = pIspChData->_uIspDevId;
    pvVar2 = COMMON_ISP_GetDrvHnd(uDevId);
    if (pvVar2 == (DRV_ISP_HANDLE)0x0)
        return;
    eMode = pIspChData->_eIspRunMode;
    MVar1 = COMMON_ISP_IsRealtimeMode(eMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (MVar1 == 0)
        return;
    MVar1 = COMMON_ISP_IsEnableHdrPipe(eMode);
    if (MVar1 == 0)
        goto LAB_60033df0;
    MVar1 = COMMON_ISP_IsHdrDcgType(pIspChData->stHdrCfg.eHDRMode);
    if (MVar1 != 0)
    {
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + uDevId,E_ISP_MODULE_RDMA,(void *)0x1);
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDMA,(void *)0x1);
        DRV_ISP_DMA_RawStorePipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,1);
        DRV_ISP_DMA_RawFetchPipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,1);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDMA,(void *)0x1);
        goto LAB_60033df0;
    }
    DRV_ISP_ModulePrepare(g_stDrvIspHnd + uDevId,E_ISP_MODULE_RDMA,(void *)0x1);
    DRV_ISP_DMA_DmaDoubleBuffEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,0,0);
    DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
    DRV_ISP_DMA_DmaWdmaFifoConfig(g_stDrvIspHnd + pIspChData->_uIspDevId,1);
    CamOsMemset(&tRawStoreCfg,0,0x80);
    switch (pIspChData->_stIspCfgAttr.eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer8BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR 8-bits\n";
            LAB_60033cac:
                CamOsPrintf(pcVar5);
            }
            break;
        case ISP_DATAPRECISION_10:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer10BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR 10-bits\n";
                goto LAB_60033cac;
            }
            break;
        case ISP_DATAPRECISION_12:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer12BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR 12-bits\n";
                goto LAB_60033cac;
            }
            break;
        default:
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1e) < 0)
                CamOsPrintf("[%s] data precision error!! fmt: %d\n","COMMON_ISP_HdrPipeInit", pIspChData->_stIspCfgAttr.eIspDataPrecision);
            break;
        case ISP_DATAPRECISION_16:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR 16-bits\n";
                goto LAB_60033cac;
            }
            break;
        case ISP_DATAPRECISION_FBC_12:
            tRawStoreCfg.ePixelFmt = eCameraPixelFmtDomain_BayerFbc12;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR FBC12\n";
                goto LAB_60033cac;
            }
    }
    uVar4 = pIspChData->_uIspDevId;
    tRawStoreCfg.eIspDataPrecision = pIspChData->_stIspCfgAttr.eIspDataPrecision;
    tRawStoreCfg.nIsRawStoreAutoMode = 1;
    tRawStoreCfg.nIsRawStoreRingMode = 1;
    tRawStoreCfg.eBayerID = pIspChData->_stIspCfgAttr.eSnrBayerID;
    tRawStoreCfg.nWidth = g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nWidth;
    tRawStoreCfg.nHeight = g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nHeight;
    tRawStoreCfg.nPitch[0] = g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nPitch;
    *(u32 *)&tRawStoreCfg.nPhysAddr[0] = (u32)g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nMiuAddr ;
    *(u32 *)((char *)&tRawStoreCfg.nPhysAddr[0] + 4) = *(u32 *)((int)&g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nMiuAddr + 4);
    LIBCAMERA_CameraIspRawStoreConfig(uVar4,eRawStoreNode_P1HEAD,&tRawStoreCfg);
    CamOsMemset(&tRawFetchCfg,0,0x48);
    switch (pIspChData->_stIspCfgAttr.eIspDataPrecision)
    {
        case ISP_DATAPRECISION_8:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer8BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR 8-bits\n";
            LAB_60033d72:
                CamOsPrintf(pcVar5);
            }
            break;
        case ISP_DATAPRECISION_10:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer10BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR 10-bits\n";
                goto LAB_60033d72;
            }
            break;
        case ISP_DATAPRECISION_12:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer12BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR 12-bits\n";
                goto LAB_60033d72;
            }
            break;
        default:
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1e) < 0)
                CamOsPrintf("[%s] data precision error!! fmt: %d\n","COMMON_ISP_HdrPipeInit", pIspChData->_stIspCfgAttr.eIspDataPrecision);
            break;
        case ISP_DATAPRECISION_16:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_Bayer16BPP;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR 16-bits\n";
                goto LAB_60033d72;
            }
            break;
        case ISP_DATAPRECISION_FBC_12:
            tRawFetchCfg.ePixelFmt = eCameraPixelFmtDomain_BayerFbc12;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1c) < 0)
            {
                pcVar5 = "\0014HDR FBC12\n";
                goto LAB_60033d72;
            }
    }
    tRawFetchCfg.eBayerID = pIspChData->_stIspCfgAttr.eSnrBayerID;
    uVar4 = pIspChData->_uIspDevId;
    tRawFetchCfg.nIsRawFetchAutoMode = 1;
    tRawFetchCfg.nWidth = g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nWidth;
    tRawFetchCfg.nHeight = g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nHeight;
    tRawFetchCfg.nPitch = g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nPitch;
    tRawFetchCfg.nStartX = 0;
    tRawFetchCfg.nPhysAddr = g_stCommonIspDev[uVar4].stIspHdrBufPoolInfo.nMiuAddr;
    uVar4 = LIBCAMERA_IspMidGetHdrRingDivider(uVar4);
    tRawFetchCfg.eHdrType = pIspChData->stHdrCfg.eHDRMode;
    tRawFetchCfg.nIsRawFetchRingMode = (u32)(uVar4 != 0);
    LIBCAMERA_CameraIspRawFetchConfig(pIspChData->_uIspDevId,eRawFetchNode_P1HEAD,&tRawFetchCfg);
LAB_60033df0:
    DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,NULL);
    DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDMA,NULL);
    DRV_ISP_DMA_RawStorePipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
    DRV_ISP_DMA_RawFetchPipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
    DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,NULL);
    DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDMA,NULL);
}

void COMMON_ISP_HdrPipeDeInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    DRV_ISP_HANDLE pvVar2;
    IspPipeModule_e eIspModuleId;
    IspRunMode_e eMode;
    void *pData;
    MS_U32 uDevId;
    u32 uVar3;

    uDevId = pIspChData->_uIspDevId;
    pvVar2 = COMMON_ISP_GetDrvHnd(uDevId);
    if (pvVar2 == (DRV_ISP_HANDLE)0x0)
        return;
    DRV_ISP_ModulePrepare(g_stDrvIspHnd + uDevId,E_ISP_MODULE_RDMA,(void *)0x1);
    DRV_ISP_DMA_DmaDoubleBuffEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,0,0);
    eMode = pIspChData->_eIspRunMode;
    MVar1 = COMMON_ISP_IsRealtimeMode(eMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    uVar3 = pIspChData->_uIspDevId;
    if (MVar1 == 0)
    {
        MVar1 = COMMON_ISP_IsEnableHdrPipe(eMode);
        if (MVar1 == 0)
        {
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + uVar3,E_ISP_MODULE_RDMA,NULL);
            DRV_ISP_DMA_RawFetchPipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
            uVar3 = pIspChData->_uIspDevId;
        }
        else
        {
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + uVar3,E_ISP_MODULE_WDMA,NULL);
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDMA,(void *)0x1);
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,NULL);
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
            DRV_ISP_DMA_RawFetchPipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
            DRV_ISP_DMA_RawFetchPipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,1);
            DRV_ISP_DMA_DmaFbdEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,0,0);
            DRV_ISP_DMA_DmaFbdEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
            DRV_ISP_HdrEngineEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
            DRV_ISP_DMA_DmaRingBufferEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
            DRV_ISP_DMA_DmaFetchRingBufferEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
            DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDMA,NULL);
            DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDMA,(void *)0x1);
            DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,NULL);
            uVar3 = pIspChData->_uIspDevId;
        }
        pData = (void *)(u32)(MVar1 != 0);
        eIspModuleId = E_ISP_MODULE_RDMA;
    }
    else
    {
        MVar1 = COMMON_ISP_IsEnableHdrPipe(eMode);
        if (MVar1 == 0)
            goto LAB_60033fe8;
        MVar1 = COMMON_ISP_IsHdrDcgType(pIspChData->stHdrCfg.eHDRMode);
        if (MVar1 != 0)
        {
            DRV_ISP_HdrEngineEnable(g_stDrvIspHnd + uVar3,0);
            goto LAB_60033fe8;
        }
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + uVar3,E_ISP_MODULE_WDMA,(void *)0x1);
        DRV_ISP_DMA_RawStorePipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,1);
        DRV_ISP_DMA_RawFetchPipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,1);
        DRV_ISP_DMA_DmaFbcEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
        DRV_ISP_DMA_DmaFbdEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
        DRV_ISP_DMA_DmaWdmaFifoConfig(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
        DRV_ISP_HdrEngineEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
        DRV_ISP_DMA_DmaRingBufferEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
        DRV_ISP_DMA_DmaFetchRingBufferEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
        DRV_ISP_DMA_WdmaSetFrameIndexMode(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
        DRV_ISP_DMA_RdmaSetFrameIndexMode(g_stDrvIspHnd + pIspChData->_uIspDevId,1,0);
        uVar3 = pIspChData->_uIspDevId;
        pData = (void *)0x1;
        eIspModuleId = E_ISP_MODULE_WDMA;
    }
    DRV_ISP_ModuleConfirm(g_stDrvIspHnd + uVar3,eIspModuleId,pData);
LAB_60033fe8:
    DRV_ISP_DMA_DmaDoubleBuffEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,0,1);
    DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_RDMA,(void *)0x1);
}

void COMMON_ISP_InsideLdcInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL bIsRotMode;
    DRV_ISP_HANDLE stDrvHnd;
    int s32Val;
    u32 u32InHeight;
    u32 u32Width2;
    u32 u32Val3;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDrvHnd = COMMON_ISP_GetDrvHnd(uDevId);
    if (((stDrvHnd != (DRV_ISP_HANDLE)0) && (pIspChData->bIsInsideLdcUsed != 0)) &&
        (s32Val = DRV_ISP_InsideLdcInit(g_stDrvIspHnd + uDevId, &pIspChData->stLdcInfo), s32Val != -1))
    {
        u32Val3 = (u32)pIspChData->_stIspCfgAttr.u16InWidth;
        u32InHeight = (u32)pIspChData->_stIspCfgAttr.u16InHeight;
        bIsRotMode = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
        u32Width2 = u32InHeight;
        if (!bIsRotMode)
        {
            u32Width2 = u32Val3;
            u32Val3 = u32InHeight;
        }
        pIspChData->stLdcInfo.u32Width = u32Width2;
        pIspChData->stLdcInfo.u32Height = u32Val3;
    }
}

void COMMON_ISP_InsideLdcDeinit(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDrvHnd;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDrvHnd = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDrvHnd != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_InsideLdcDeinit(g_stDrvIspHnd + uDevId, &pIspChData->stLdcInfo);
        return;
    }
}

MS_S32 COMMON_ISP_InsideLdcConfig(MS_U32 uDevId, MS_U32 uChnId, MI_ISP_LdcAttr_t stParam)
{
    DRV_ISP_HANDLE stDrvHnd;
    CommonIspChData_t *pIspChDatas;
    IspInsideLdcParam_t stLdcParam;

    if (!uDevId)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        pIspChDatas = g_stCommonIspDev[0]._pIspChDatas[uChnId];
        if (pIspChDatas)
        {
            stLdcParam.u0 = stParam.u32CenterXOffset;
            stLdcParam.v0 = stParam.u32CenterYOffset;
            stLdcParam.alpha = stParam.s32Alpha;
            stLdcParam.beta = stParam.s32Beta;
            stDrvHnd = COMMON_ISP_GetDrvHnd(pIspChDatas->_uIspDevId);
            if (stDrvHnd != (DRV_ISP_HANDLE)0)
            {
                CamOsMemcpy(&pIspChDatas->stLdcInfo.stParam, &stLdcParam, sizeof(stLdcParam));
                pIspChDatas->stLdcInfo.u32CropLeft = stParam.u32CropLeft;
                pIspChDatas->stLdcInfo.u32CropRight = stParam.u32CropRight;
            }
            CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
            return 0;
        }
        ISPMID_ERR("%s pIspChData was NULL! uDevId:%d uChnId:%d\n", __FUNCTION__, 0, uChnId);
    }
    else
    {
        ISPMID_ERR("%s uDevId:%d was invalid\n", __FUNCTION__, uDevId);
    }
    return -1;
}

void COMMON_ISP_InsideLdcOnline(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE handle;

    handle = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (handle != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_InsideLdcSetEn(handle, &pIspChData->stLdcInfo, 0x01);
        return;
    }
}

void COMMON_ISP_InsideLdcOffline(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE handle;

    handle = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (handle != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_InsideLdcSetEn(handle, &pIspChData->stLdcInfo, 0);
        return;
    }
}

void COMMON_ISP_InsideLdcUpdate(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE handle;

    handle = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (handle != (DRV_ISP_HANDLE)0x0)
    {
        DRV_ISP_InsideLdcConfig(handle,&pIspChData->stLdcInfo);
        return;
    }
}

void COMMON_ISP_3dnrInit(CommonIspChData_t *pIspChData)
{
    u16 uVar1;
    MS_BOOL MVar2;
    DRV_ISP_HANDLE pvVar3;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;
    int iVar8;
    u32 uVar9;
    int iVar10;
    MS_U32 u32DnrEngineToEnableNum;
    Isp3dnrCompressLevel_e tDnrCompressLevel[2];

    u32DnrEngineToEnableNum = 0;
    tDnrCompressLevel[0] = eIsp3DNRCompressLevel_0;
    tDnrCompressLevel[1] = eIsp3DNRCompressLevel_0;
    pvVar3 = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (pvVar3 != (DRV_ISP_HANDLE)0x0)
    {
        COMMON_ISP_3dnrGetConfigByLevel(pIspChData->_uIsp3dnrLevel,&u32DnrEngineToEnableNum,tDnrCompressLevel);
        if ((pIspChData->stIsp3dnrHistBufPoolInfo.nMiuAddr != 0) && (pIspChData->stIsp3dnrRefBufPoolInfo.nMiuAddr != 0))
        {
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_3DNR,NULL);
            DRV_ISP_DnrEngineInit(g_stDrvIspHnd + pIspChData->_uIspDevId,0,&pIspChData->_stIspDnrCfgAttr);
            MVar2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (MVar2 == 1)
            {
                DRV_ISP_3dnrManualSwingRounderEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,(u8)pIspChData->_u64IspFrameCount & 1);
            }
            else
                DRV_ISP_3dnrAutoSwingRounderEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,1);
            DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_3DNR,NULL);
        }
        pIspChData->_stIspRotCfgAttr.eRotType = pIspChData->_eIspRotationType;
        uVar1 = pIspChData->_stIspDnrCfgAttr.u16InHeight;
        pIspChData->_stIspRotCfgAttr.u16InWidth = pIspChData->_stIspDnrCfgAttr.u16InWidth;
        pIspChData->_stIspRotCfgAttr.u16InHeight = uVar1;
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_ROT,NULL);
        DRV_ISP_RotEngineInitEx(pIspChData->_uIspDevId,g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->_stIspRotCfgAttr,&pIspChData->_stIspRotCfgParam);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_ROT,NULL);
        uVar5 = pIspChData->_stIspRotCfgParam.u32RotAction;
        if ((int)(uVar5 << 0x1f) < 0)
            pIspChData->_stIspRotCfgParam.u32RotAction = uVar5 & 0xfffffffe;
        pIspChData->_stIspMotCfgAttr.bDnrEnable = u32DnrEngineToEnableNum != 0;
        pIspChData->_stIspMotCfgAttr.eRotType = pIspChData->_eIspRotationType;
        uVar1 = pIspChData->_stIspDnrCfgAttr.u16InHeight;
        pIspChData->_stIspMotCfgAttr.u16InWidth = pIspChData->_stIspDnrCfgAttr.u16InWidth;
        pIspChData->_stIspMotCfgAttr.u16InHeight = uVar1;
        MVar2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if ((MVar2 != 0) && (MVar2 = HalIspTnrIsEnablePingPong(pIspChData->_uIsp3dnrLevel), MVar2 != 0))
        {
            uVar4 = (u32)pIspChData->stIsp3dnrMotBufPoolInfo.nMiuAddr;
            iVar6 = *(int *)((int)&pIspChData->stIsp3dnrMotBufPoolInfo.nMiuAddr + 4);
            uVar5 = pIspChData->stIsp3dnrMotBufPoolInfo.nBufSize;
            uVar9 = (u32)pIspChData->_u64IspFrameCount;
            iVar10 = *(int *)((int)&pIspChData->_u64IspFrameCount + 4);
            iVar7 = uVar4 + uVar5;
            iVar8 = iVar6 + (u32)((u32)(uVar4) + (u32)(uVar5) < (u32)(uVar4));
            if ((uVar9 & 1) == 0)
            {
                *(int *)pIspChData->_stIspMotCfgAttr.u32MotBaseWdmaAddr = iVar7;
                *(int *)((int)pIspChData->_stIspMotCfgAttr.u32MotBaseWdmaAddr + 4) = iVar8;
                *(u32 *)pIspChData->_stIspMotCfgAttr.u32MotBaseRdmaAddr = uVar4;
                *(int *)((int)pIspChData->_stIspMotCfgAttr.u32MotBaseRdmaAddr + 4) = iVar6;
            }
            else
            {
                *(u32 *)pIspChData->_stIspMotCfgAttr.u32MotBaseWdmaAddr = uVar4;
                *(int *)((int)pIspChData->_stIspMotCfgAttr.u32MotBaseWdmaAddr + 4) = iVar6;
                *(int *)pIspChData->_stIspMotCfgAttr.u32MotBaseRdmaAddr = iVar7;
                *(int *)((int)pIspChData->_stIspMotCfgAttr.u32MotBaseRdmaAddr + 4) = iVar8;
            }
            if ((iVar10 == 0 && uVar9 < 0xb) && (uVar5 = IspLogGetEn(), (int)(uVar5 << 0x1c) < 0))
                CamOsPrintf("\0014[%s]FC=%d,0x%llx,0x%llx-\n", "COMMON_ISP_3dnrInit", (int)pIspChData->_u64IspFrameCount, pIspChData->_stIspMotCfgAttr.u32MotBaseWdmaAddr[0], pIspChData->_stIspMotCfgAttr.u32MotBaseRdmaAddr[0]);
        }
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_TNR,NULL);
        DRV_ISP_TnrRingChnSwitch(g_stDrvIspHnd + pIspChData->_uIspDevId,pIspChData->_uIspChnId);
        MVar2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        DRV_ISP_TnrEngineInit(g_stDrvIspHnd + pIspChData->_uIspDevId,&pIspChData->_stIspMotCfgAttr, pIspChData->_stIspDnrCfgAttr.eCompressLevel,MVar2, (u8)pIspChData->_u32IspPipeAction & 2);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_TNR,NULL);
    }
}

void COMMON_ISP_3dnrDeInit(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDrvHnd;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDrvHnd = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDrvHnd != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_DnrEngineDeInit(g_stDrvIspHnd + uDevId, 0);
        DRV_ISP_DnrEngineClockEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, 0);
        DRV_ISP_RotEngineDeInit(g_stDrvIspHnd + pIspChData->_uIspDevId);
        DRV_ISP_TnrEngineDeInit(g_stDrvIspHnd + pIspChData->_uIspDevId);
        DRV_ISP_NeEngineDeInit(g_stDrvIspHnd + pIspChData->_uIspDevId);
        return;
    }
}

void COMMON_ISP_3dnrSoftwareResetAfter1stFrame(CommonIspChData_t *pIspChData)
{
    DRV_ISP_3aStatisticConfig(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->_stIspCfgAttr);
    DRV_ISP_SetAfSource(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->_stIspCfgAttr.u8AfSource);
}

void COMMON_ISP_3dnrEnable(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState)
{
    MS_BOOL MVar1;
    DRV_ISP_HANDLE pvVar2;
    u32 uVar3;
    MS_U32 u32DnrEngineToEnableNum;
    Isp3dnrCompressLevel_e tDnrCompressLevel[2];

    u32DnrEngineToEnableNum = 0;
    tDnrCompressLevel[0] = eIsp3DNRCompressLevel_0;
    tDnrCompressLevel[1] = eIsp3DNRCompressLevel_0;
    pvVar2 = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (pvVar2 != (DRV_ISP_HANDLE)0x0)
    {
        COMMON_ISP_3dnrGetConfigByLevel(pIspChData->_uIsp3dnrLevel,&u32DnrEngineToEnableNum,tDnrCompressLevel);
        MVar1 = COMMON_ISP_IsBayer(eCameraPixelFmtDomain_Invalid,pIspChData);
        DRV_ISP_DnrEngineClockEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,0,MVar1 != 0);
        if (u32DnrEngineToEnableNum != 0)
        {
            if ((int)(pIspChData->_u32IspPipeAction << 0x1e) < 0)
            {
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1f) < 0)
                    CamOsPrintf("Ch:%d FC:%d 3DNR_1st_frame\n",pIspChData->_uIspChnId, (int)pIspChData->_u64IspFrameCount);
                DRV_ISP_DnrEngineTrigger1stFrame(g_stDrvIspHnd + pIspChData->_uIspDevId,0,u32DnrEngineToEnableNum != 0);
                DRV_ISP_TnrRingChnSwitch(g_stDrvIspHnd + pIspChData->_uIspDevId,pIspChData->_uIspChnId);
                DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_TNR,NULL);
                MVar1 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                DRV_ISP_TnrEngineInit(g_stDrvIspHnd + pIspChData->_uIspDevId,&pIspChData->_stIspMotCfgAttr, pIspChData->_stIspDnrCfgAttr.eCompressLevel,MVar1, (u8)pIspChData->_u32IspPipeAction & 2);
                DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_TNR,NULL);
            }
            else if ((int)(pIspChData->_u32IspPipeAction << 0x1d) < 0)
            {
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1f) < 0)
                    CamOsPrintf("Ch:%d FC:%d 3DNR_1st_after_frame\n",pIspChData->_uIspChnId, (int)pIspChData->_u64IspFrameCount);
                COMMON_ISP_3dnrSoftwareResetAfter1stFrame(pIspChData);
            }
        }
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_3DNR,NULL);
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_TNR,NULL);
        DRV_ISP_DnrEngineEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,0,u32DnrEngineToEnableNum != 0);
        DRV_ISP_TnrEngineEnable(g_stDrvIspHnd + pIspChData->_uIspDevId,u32DnrEngineToEnableNum != 0);
        if ((pIspChData->_uIsp3dnrLevel != 0) && ((int)(pIspChData->_u32IspPipeAction << 0x1c) < 0))
            DRV_ISP_TnrEngineUpdate(g_stDrvIspHnd + pIspChData->_uIspDevId, pIspChData->_stIspDnrCfgAttr.eCompressLevel,(u32)pIspChData->_u64IspFrameCount);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_TNR,NULL);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_3DNR,NULL);
        if ((eIspRunState != E_ISP_STATE_INIT) && (-1 < (int)(pIspChData->_u32IspPipeAction << 0x1e)))
        {
            DRV_ISP_TnrRingChnSwitch(g_stDrvIspHnd + pIspChData->_uIspDevId,pIspChData->_uIspChnId);
            DRV_ISP_TnrRingChnRingUpdate(g_stDrvIspHnd + pIspChData->_uIspDevId,&pIspChData->_stIspMotCfgAttr, pIspChData->_stIspDnrCfgAttr.eCompressLevel);
        }
    }
}

void COMMON_ISP_AwbSwitchSourceHdrPipe(CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    ISP_AWB_SOURCE_SELECT_e eAwbSrcSel;
    ISP_AWB_SOURCE_SELECT_e IVar2;

    MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
    if ((MVar1 != 0) && (pIspChData->_bIspInject3aProc == 0))
    {
        IVar2 = pIspChData->_eIspAwbSrcSelDefLe;
        eAwbSrcSel = pIspChData->_eIspAwbSrcSelDefSe;
        if (pIspChData->_eIspAwbSrcSel == pIspChData->_eIspAwbSrcSelDefSe)
            eAwbSrcSel = IVar2;
        DRV_ISP_AwbStatisticConfigHdr(g_stDrvIspHnd + pIspChData->_uIspDevId,&pIspChData->_stIspCfgAttr,eAwbSrcSel);
        DRV_ISP_AwbSwitchHwStatsForHdrPipe(g_stDrvIspHnd + pIspChData->_uIspDevId,eAwbSrcSel == IVar2);
        pIspChData->_eIspAwbSrcSel = eAwbSrcSel;
    }
}

void COMMON_ISP_HistoSwitchSourceHdrPipe(CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel;

    MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
    if ((MVar1 != 0) && (pIspChData->_bIspInject3aProc == 0))
    {
        if (pIspChData->_eIspHistoSrcSel == E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR)
        {
            eHistoSrcSel = E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR;
        }
        else
            eHistoSrcSel = E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR;
        DRV_ISP_HistoStatisticConfigHdr(g_stDrvIspHnd + pIspChData->_uIspDevId,&pIspChData->_stIspCfgAttr,eHistoSrcSel,0);
        DRV_ISP_HistoSwitchHwStatsForHdrPipe(g_stDrvIspHnd + pIspChData->_uIspDevId, eHistoSrcSel == E_HISTO_SOURCE_FROM_P1_WBG_BF_HDR,0);
        pIspChData->_eIspHistoSrcSel = eHistoSrcSel;
    }
}

void COMMON_ISP_AckTie1Cfg(CommonIspChData_t *pIspChData, u32 nPipe, u8 u8AckTieMask)
{
    MS_BOOL enable;

    if ((int)(g_nIspDbgSkipFuncFlag << 0x1d) < 0)
    {
    LAB_00044808:
        u8AckTieMask = 0;
        HalIspIcpAckTieEnable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,nPipe,1);
    }
    else
    {
        switch (u8AckTieMask)
        {
            case 0:
                goto LAB_00044808;
            case 1:
            case 3:
                enable = 0;
                break;
            case 2:
                enable = 1;
                break;
            default:
                goto LAB_00044810;
        }
        HalIspIcpAckTieEnable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,nPipe,enable);
    }
LAB_00044810:
    HalIspIsp2SclEnable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,u8AckTieMask | 1);
}

void COMMON_ISP_RunModeInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    HAL_ISP_HANDLE pvVar2;
    MS_U32 uDevId;
    u32 Line;

    uDevId = pIspChData->_uIspDevId;
    pvVar2 = COMMON_ISP_GetHalHnd(uDevId);
    if (pvVar2 != (HAL_ISP_HANDLE)0x0)
    {
        MVar1 = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid,pIspChData);
        if (MVar1 == 0)
        {
            HalIspSenDataType(g_stDrvIspHnd[uDevId].hHalIspHnd,E_ISP_PIPE_0,E_SEN_DATATYPE_BAYER);
        }
        else
        {
            HalIspSenDataType(g_stDrvIspHnd[uDevId].hHalIspHnd,E_ISP_PIPE_0,E_SEN_DATATYPE_YUV);
            HalIspSenYcOrder(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,E_ISP_PIPE_0, pIspChData->_stIspCfgAttr.eYuvOrder);
        }
        HalIspSenBayerFmt(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,E_ISP_PIPE_0, pIspChData->_stIspCfgAttr.eSnrBayerID);
        HalIspInputImageResolution(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,E_ISP_PIPE_0, pIspChData->_stIspCfgAttr.u16InWidth - 1, pIspChData->_stIspCfgAttr.u16InHeight - 1);
        HalIspSetLineCountInt0(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,pIspChData->_stIspCfgAttr.tCrop.h) ;
        MVar1 = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
        if (MVar1 == 0)
        {
            Line = pIspChData->_stIspCfgAttr.tCrop.h;
        }
        else
            Line = pIspChData->_stIspCfgAttr.tCrop.w;
        HalIspSetIspOutputLineCountInt(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,E_ISP_PIPE_0,Line);
        HalIspPowerOnOffSram(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, (u32)pIspChData->_stIspCfgAttr.u16InWidth);
        COMMON_ISP_AckTie1Cfg(pIspChData,0,pIspChData->_stIspCfgAttr.u8IspAckTie1Mask);
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_HDR,NULL);
        MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
        HalIspHdrEnable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,MVar1);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_HDR,NULL);
        MVar1 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
        if (MVar1 != 0)
        {
            HalIspSenBayerFmt(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,E_ISP_PIPE_1, pIspChData->_stIspCfgAttr.eSnrBayerID);
            HalIspInputImageResolution(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,E_ISP_PIPE_1, pIspChData->_stIspCfgAttr.u16InWidth - 1, pIspChData->_stIspCfgAttr.u16InHeight - 1);
            HalIspSetHdrBufLineCountY(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, pIspChData->_stIspCfgAttr.tCrop.h);
            HalIspSetHdrCoreLineCountY(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, pIspChData->_stIspCfgAttr.tCrop.h);
            return;
        }
    }
}

void COMMON_ISP_PipeActionUpdate(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    u32 u32IspPipeAction;
    u32 u32IspPipeAction2;
    MS_BOOL bVal2;

    if (!pIspChData)
    {
        return;
    }
    bVal = HalIspIsRotEngineType(pIspChData->_eIspRotationType);
    if (((bVal == 0) &&
         (pIspChData->_u64IspFrameCount < 2)) ||
        ((bVal = HalIspIsRotEngineType(pIspChData->_eIspRotationType), bVal == 0x01 &&
                                                                           ((bVal = HalIspIsModuleAfterRot(E_ISP_MODULE_WDR), bVal != 0 &&
                                                                                                                                  (pIspChData->_u64IspFrameCount < 3))))))
    {
        bVal2 = false;
        pIspChData->_u32IspPipeAction |= 1;
    }
    else
    {
        bVal2 = (pIspChData->_u32IspPipeAction & 1) != 0;
        if (bVal2)
        {
            pIspChData->_u32IspPipeAction &= 0xfffffffe;
        }
    }
    u32IspPipeAction = pIspChData->_u32IspPipeAction;
    if ((u32IspPipeAction & 1) || (bVal2))
    {
        u32IspPipeAction2 = u32IspPipeAction | 2;
    }
    else if (u32IspPipeAction & 2)
    {
        u32IspPipeAction2 = (u32IspPipeAction & 0xfffffffd) | 12;
    }
    else
    {
        if (!(u32IspPipeAction & 4))
            goto next;
        u32IspPipeAction2 = u32IspPipeAction & 0xfffffffb;
    }
    pIspChData->_u32IspPipeAction = u32IspPipeAction2;
next:
    u32IspPipeAction = pIspChData->_u32IspPipeAction;
    if (pIspChData->_u64IspFrameCount == 1)
    {
        u32IspPipeAction2 = u32IspPipeAction | 0x10;
    }
    else
    {
        if (!(u32IspPipeAction & 0x10))
        {
            return;
        }
        u32IspPipeAction2 = u32IspPipeAction & 0xffffffef;
    }
    pIspChData->_u32IspPipeAction = u32IspPipeAction2;
}

int COMMON_ISP_FullConfig(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState)
{
    MI_BOOL bVar1;
    MS_BOOL MVar2;
    MS_BOOL bIsSnrYuvIn;
    DRV_ISP_HANDLE pvVar3;
    MS_U32 MVar4;
    void *pvVar5;
    MS_U32 MVar6;
    IspRunMode_e IVar7;
    YUV_ORDER u32DataOrder;
    u32 uVar8;
    u32 uVar9;
    void *pvVar10;
    __typeof__(g_stCommonIspDev[0]._stIspMemAlloc.flush_cache) p_Var11;
    BufPoolElm_t *pBVar12;
    MI_BOOL bVar13;
    ss_miu_addr_t nMiuAddr;
    u64 uVar14;
    IspAllStats_t stIspAllStatsWorkingBuf;

    MVar6 = pIspChData->_uIspDevId;
    pvVar3 = COMMON_ISP_GetDrvHnd(MVar6);
    if (pvVar3 == (DRV_ISP_HANDLE)0x0)
        return -1;
    if (eIspRunState == E_ISP_STATE_RUNTIME)
    {
        IVar7 = pIspChData->_eIspRunMode;
        MVar2 = COMMON_ISP_IsFrameMode(IVar7,~E_MHAL_ISP_INPUT_MODE_INVALID);
        bVar13 = MVar2 != 0;
        MVar2 = COMMON_ISP_IsRealtimeMode(IVar7,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (MVar2 == 0)
        {
            uVar9 = 1;
        }
        else
        {
            uVar8 = pIspChData->_u32CountSkip3a;
            if (uVar8 != 0)
                pIspChData->_u32CountSkip3a = uVar8 - 1;
            uVar9 = (u32)(uVar8 == 0);
            MVar6 = COMMON_ISP_ChnOpenedNum(MVar6);
            if (1 < MVar6)
            {
                uVar9 = 1;
                bVar13 = 1;
            }
        }
        bVar1 = 1;
        COMMON_ISP_PipeActionUpdate(pIspChData);
    }
    else if (eIspRunState < (E_ISP_STATE_RUNTIME|E_ISP_STATE_INIT))
    {
        if (eIspRunState == E_ISP_STATE_INIT)
        {
            MVar2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            uVar9 = 1;
            if (MVar2 == 0)
            {
                bVar13 = 0;
                bVar1 = 0;
            }
            else
            {
                bVar13 = 1;
                bVar1 = 1;
            }
        }
        else
        {
        LAB_60034ada:
            uVar9 = 0;
            bVar1 = 0;
            bVar13 = 0;
        }
    }
    else
    {
        if (0x18 < eIspRunState - E_ISP_STATE_EXEC_SENSOR)
            goto LAB_60034ada;
        bVar1 = 0;
        bVar13 = 0;
        uVar9 = 0x1000101U >> ((eIspRunState - E_ISP_STATE_EXEC_SENSOR) & 0xff) & 1;
    }
    IVar7 = pIspChData->_eIspRunMode;
    MVar2 = COMMON_ISP_IsRealtimeMode(IVar7,~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (((MVar2 != 0) && (eIspRunState == E_ISP_STATE_INIT)) || ((MVar2 = COMMON_ISP_IsFrameMode(IVar7,~E_MHAL_ISP_INPUT_MODE_INVALID), MVar2 != 0 && (eIspRunState == E_ISP_STATE_RUNTIME))))
        DRV_ISP_EnableHwRegShadow(g_stDrvIspHnd + pIspChData->_uIspDevId,0,0);
    if (bVar13)
    {
        HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,3,(u16)pIspChData->_uIspChnId);
        IVar7 = pIspChData->_eIspRunMode;
        MVar2 = COMMON_ISP_IsRealtimeMode(IVar7,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if ((MVar2 != 0) && (MVar2 = COMMON_ISP_IsEnableHdrPipe(IVar7), MVar2 == 0))
            COMMON_ISP_SelectIspPipeSource(pIspChData);
        COMMON_ISP_WdrInit(pIspChData,pIspChData->stIspWdrBufPoolInfo.nMiuAddr, pIspChData->stIspWdrSmaBufPoolInfo.nMiuAddr);
        COMMON_ISP_RunModeInit(pIspChData);
        COMMON_ISP_HdrPipeInit(pIspChData);
        COMMON_ISP_3dnrInit(pIspChData);
        COMMON_ISP_InsideLdcInit(pIspChData);
        COMMON_ISP_InsideLdcUpdate(pIspChData);
        if (pIspChData->bIsInsideLdcUsed == 0)
        {
            COMMON_ISP_InsideLdcOffline(pIspChData);
        }
        else
            COMMON_ISP_InsideLdcOnline(pIspChData);
        if (bVar1)
        {
        LAB_60034cb2:
            COMMON_ISP_WdrUpdate(pIspChData);
            COMMON_ISP_3dnrEnable(pIspChData,eIspRunState);
            if (pIspChData->bIsInsideLdcUsed != 0)
                COMMON_ISP_InsideLdcUpdate(pIspChData);
            if (!bVar13)
                goto LAB_60034c1a;
        }
    LAB_60034cd0:
        COMMON_ISP_3aIqConfig(pIspChData);
        COMMON_ISP_AckTie1Cfg(pIspChData,0,pIspChData->_stIspCfgAttr.u8IspAckTie1Mask);
        pIspChData->_bIsRunStateExecIspPipe = 0;
    }
    else
    {
        if (bVar1)
            goto LAB_60034cb2;
    LAB_60034c1a:
        if (pIspChData->_bIsRunStateExecIspPipe != 0)
            goto LAB_60034cd0;
    }
    if (pIspChData->tDataGen.bStatusChangeFlag != 0)
    {
        MVar2 = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid,pIspChData);
        if (MVar2 == 0)
        {
            u32DataOrder = pIspChData->_stIspCfgAttr.eSnrBayerID;
        }
        else
            u32DataOrder = pIspChData->_stIspCfgAttr.eYuvOrder;
        MVar2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        bIsSnrYuvIn = COMMON_ISP_IsYuv(pIspChData->tDataGen.eInputFmt,NULL);
        DRV_ISP_DatagenConfig(g_stDrvIspHnd + pIspChData->_uIspDevId,MVar2,pIspChData->tDataGen.u32Width, pIspChData->tDataGen.u32Height,bIsSnrYuvIn,pIspChData->tDataGen.bEnable, u32DataOrder);
        pIspChData->tDataGen.bStatusChangeFlag = 0;
    }
    if (uVar9 != 0)
        COMMON_ISP_ProcFrameIQ(pIspChData,eIspRunState);
    if (((!bVar1) || (pIspChData->hIspStatsBufPoolHnd == (BufPoolHandle)0x0)) || ((pIspChData->_uIspCtrlFlag & 0x73) == 0))
        goto LAB_60034ef2;
    MVar6 = pIspChData->_uIspDevId;
    if (g_stCommonIspDev[MVar6].bIspSuspendStatus == 0)
    {
        MVar2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (MVar2 != 0)
        {
            pBVar12 = pIspChData->hIspStatsBufFinishedHnd;
            if (pBVar12 != NULL)
            {
                MVar4 = COMMON_ISP_ChnOpenedNum(MVar6);
                if (MVar4 == 1)
                {
                    pvVar5 = BufGetVirtAddr(pBVar12);
                    DRV_ISP_AssignAllStatsRefBuf(g_stDrvIspHnd + MVar6,pvVar5,&pIspChData->_pstIspAllStatsRefBuf);
                }
                MVar2 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
                if ((MVar2 == 1) && (pIspChData->hIspStatsBufWorkingHnd != NULL))
                {
                    uVar8 = pIspChData->_uIspDevId;
                    pvVar5 = BufGetVirtAddr(pIspChData->hIspStatsBufWorkingHnd);
                    DRV_ISP_AssignAllStatsRefBuf(g_stDrvIspHnd + uVar8,pvVar5,&stIspAllStatsWorkingBuf);
                    if (((pIspChData->_eIspAwbSrcSel == E_AWB_SOURCE_P0_OBC_BF_HDR) && (pvVar10 = pIspChData->_pstIspAllStatsRefBuf.pAWB, pvVar5 = stIspAllStatsWorkingBuf.pAWB, pvVar10 != NULL)) || (pvVar10 = pIspChData->_pstIspAllStatsRefBuf.pAWB_short_frame, pvVar5 = stIspAllStatsWorkingBuf.pAWB_short_frame, pvVar10 != NULL))
                    {
                        uVar9 = HalIspHwStatisticsGetSizeAWB();
                        CamOsMemcpy(pvVar5,pvVar10,uVar9);
                    }
                    if (((pIspChData->_eIspHistoSrcSel == E_HISTO_SOURCE_FROM_P0_WBG_BF_HDR) && (pvVar10 = pIspChData->_pstIspAllStatsRefBuf.pHisto0, pvVar5 = stIspAllStatsWorkingBuf.pHisto0, pvVar10 != NULL)) || (pvVar10 = pIspChData->_pstIspAllStatsRefBuf.pHisto0_Short_Frame, pvVar5 = stIspAllStatsWorkingBuf.pHisto0_Short_Frame, pvVar10 != NULL))
                    {
                        uVar9 = HalIspHwStatisticsGetSizeHisto();
                        CamOsMemcpy(pvVar5,pvVar10,uVar9);
                    }
                }
            }
            pIspChData->hIspStatsBufFinishedHnd = pIspChData->hIspStatsBufWorkingHnd;
            MVar2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (MVar2 != 0)
            {
                pBVar12 = BufPoolForceGet(pIspChData->hIspStatsBufPoolHnd);
                goto LAB_60034e50;
            }
        }
        pBVar12 = BufPoolGet(pIspChData->hIspStatsBufPoolHnd);
    }
    else
        pBVar12 = pIspChData->hIspStatsBufWorkingHnd;
LAB_60034e50:
    pIspChData->hIspStatsBufWorkingHnd = pBVar12;
    if (pBVar12 != NULL)
    {
        uVar8 = pIspChData->_uIspDevId;
        nMiuAddr = BufGetMiuAddr(pBVar12);
        pvVar5 = BufGetVirtAddr(pBVar12);
        uVar9 = BufPoolGetElmSize(pIspChData->hIspStatsBufPoolHnd);
        DRV_ISP_AssignHwStatisticsBuffer(g_stDrvIspHnd + uVar8,nMiuAddr,pvVar5,uVar9);
        p_Var11 = g_stCommonIspDev[pIspChData->_uIspDevId]._stIspMemAlloc.flush_cache;
        pvVar5 = BufGetVirtAddr(pBVar12);
        uVar9 = BufPoolGetElmSize(pIspChData->hIspStatsBufPoolHnd);
        (*p_Var11)(pvVar5,uVar9);
    }
    if (eIspRunState == E_ISP_STATE_RUNTIME)
    {
        uVar14 = (((u64)((u32)((u32)pIspChData->_u64IspFrameCount) % (u32)(pIspChData->stIsp3aFrameCntInfo.nIsp3aFramePeriodTotal)) << 32) | ((u32)((u32)pIspChData->_u64IspFrameCount) / (u32)(pIspChData->stIsp3aFrameCntInfo.nIsp3aFramePeriodTotal)));
        uVar9 = (u32)(uVar14 >> 0x20);
        if (((int)(pIspChData->_uIspCtrlFlag << 0x1a) < 0) && ((1 << (uVar9 & 0xff) & pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwb) != 0))
            COMMON_ISP_AwbSwitchSourceHdrPipe(pIspChData);
        if (((int)(pIspChData->_uIspCtrlFlag << 0x1b) < 0) && ((1 << (uVar9 & 0xff) & pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAe) != 0))
            COMMON_ISP_HistoSwitchSourceHdrPipe(pIspChData);
    }
LAB_60034ef2:
    MVar2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (MVar2 == 0)
    {
        if (eIspRunState != E_ISP_STATE_RUNTIME)
            return 0;
    }
    else if (1 < eIspRunState - E_ISP_STATE_INIT)
        return 0;
    HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,0,(u16)pIspChData->_u64IspFrameCount);
    MVar2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    if ((MVar2 != 0) && (eIspRunState == E_ISP_STATE_INIT))
        DRV_ISP_EnableHwRegShadow(g_stDrvIspHnd + pIspChData->_uIspDevId,0,1);
    return 0;
}

void COMMON_ISP_3aFrameCntInit(CommonIspChData_t *pIspChData, u32 nSerialCh)
{
    MS_BOOL bIspInject3aProc;
    u32 u32AEGainDelay;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32AEShutterDelay;

    if (pIspChData)
    {
        u32AEGainDelay = pIspChData->_stIspSnrInfo.nAEGainDelay;
        u32AEShutterDelay = pIspChData->_stIspSnrInfo.nAEShutterDelay;
        u32Val2 = u32AEGainDelay;
        if (u32AEGainDelay < u32AEShutterDelay)
        {
            u32Val2 = u32AEShutterDelay;
        }
        if (!u32Val2)
        {
            pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffSnrShutter = 0;
            pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffSnrGain = 0;
            u32Val3 = 1;
        }
        else
        {
            u32Val3 = u32Val2 - 1;
            pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffSnrShutter = u32Val2 - u32AEShutterDelay;
            pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffSnrGain = u32Val2 - u32AEGainDelay;
        }
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFramePeriodTotal = 3;
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAe = 7;
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwb = 7;
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwbPerFrame = 3;
        bIspInject3aProc = pIspChData->_bIspInject3aProc;
        pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffIspGain = u32Val3;
        pIspChData->stIsp3aFrameCntInfo._u32FrmCntDiffApplyIq = 1;
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountSetGain = 1;
        if (!bIspInject3aProc)
        {
            u32Val3 = 1;
        }
        else
        {
            u32Val3 = 7;
        }
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoIq = u32Val3;
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountSetShutter = 1;
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountShadowFrameStart = 2;
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountShadowFrameEnd = 2;
        pIspChData->u32ApplyIQFsCnt = 0;
        pIspChData->u32ApplyIQFsLostCnt = 0;
        pIspChData->u32ApplyDGainCnt = 0;
        pIspChData->u32ApplyDGainLostCnt = 0;
        pIspChData->u32MloadProcCnt = 0;
        pIspChData->u32MloadLostCnt = 0;
    }
}

MS_U32 COMMON_ISP_GetBypassCus3A(u32 nDevId, u32 nCh)
{
    return g_u32IspBypassCus3A[nDevId][nCh];
}

void COMMON_ISP_SetBypassCus3A(MS_U32 nDevId, MS_U32 nCh, MS_U32 u32Mode, MS_BOOL bIsBypass)
{
    MS_U32 stMSU32;

    if (!bIsBypass)
    {
        stMSU32 = g_u32IspBypassCus3A[nDevId][nCh] & ~u32Mode;
    }
    else
    {
        stMSU32 = g_u32IspBypassCus3A[nDevId][nCh] | u32Mode;
    }
    g_u32IspBypassCus3A[nDevId][nCh] = stMSU32;
    stMSU32 = nCh;
    ISPMID_DBG("[%s][%d][%d] g_u32IspBypassCus3A = 0x%x\n", __FUNCTION__, nDevId, nCh, g_u32IspBypassCus3A[nDevId][nCh]);
}

int COMMON_ISP_GetStatusChnCus3A(u32 nDevId, uint nSerialCh, Cus3AEnable_t *pEn)
{
    CommonIspChData_t *pIspChDatas;

    pIspChDatas = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
    if (nSerialCh > 0x3 || !pIspChDatas)
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nSerialCh);
        return -1;
    }
    if ((!pEn) || (!(pIspChDatas->_uIspCus3aFlag & 0x10)))
    {
        pEn->bAE = 0;
        if (pEn)
            goto next2;
    next:
        pEn->bAWB = 0;
        if (!pEn)
            goto next3;
    }
    else
    {
        pEn->bAE = 0x01;
    next2:
        if (!(pIspChDatas->_uIspCus3aFlag & 0x20))
            goto next;
        pEn->bAWB = 0x01;
    }
    if (pIspChDatas->_uIspCus3aFlag & 0x40)
    {
        pEn->bAF = 0x01;
        return 0;
    }
next3:
    pEn->bAF = 0;
    return 0;
}

int COMMON_ISP_EnableChnCus3A(u32 nDevId, unsigned int nSerialCh, u32 uCus3aFlag)
{
    u32 uVar1;
    int iVar2;
    MS_U32 MVar3;
    CommonIspChData_t *pIspChData;

    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
    if (nSerialCh < 4)
    {
        if (pIspChData == NULL)
        {
            uVar1 = IspLogGetEn();
            if ((uVar1 & 8) == 0)
                return 0;
            CamOsPrintf("\0014Cus3A Ch:[%u], data:%p\n",nSerialCh,NULL);
        }
        else
        {
            uVar1 = pIspChData->_uIspCus3aFlag;
            if ((((uCus3aFlag & 0x10) == 0) || (MVar3 = COMMON_ISP_GetBypassCus3A(nDevId,nSerialCh), (int)(MVar3 << 0x1f) < 0)) || (-1 < (int)(pIspChData->_uIspCtrlFlag << 0x1b)))
            {
                uVar1 = uVar1 & 0xffffffef;
            }
            else
                uVar1 = uVar1 | 0x10;
            pIspChData->_uIspCus3aFlag = uVar1;
            if ((((int)(uCus3aFlag << 0x1a) < 0) && (MVar3 = COMMON_ISP_GetBypassCus3A(nDevId,nSerialCh), -1 < (int)(MVar3 << 0x1e))) && ((int)(pIspChData->_uIspCtrlFlag << 0x1a) < 0))
            {
                uVar1 = uVar1 | 0x20;
            }
            else
                uVar1 = uVar1 & 0xffffffdf;
            pIspChData->_uIspCus3aFlag = uVar1;
            if ((((int)(uCus3aFlag << 0x19) < 0) && (MVar3 = COMMON_ISP_GetBypassCus3A(nDevId,nSerialCh), -1 < (int)(MVar3 << 0x1d))) && ((int)(pIspChData->_uIspCtrlFlag << 0x19) < 0))
            {
                uVar1 = uVar1 | 0x40;
            }
            else
                uVar1 = uVar1 & 0xffffffbf;
            pIspChData->_uIspCus3aFlag = uVar1 & 0xfffffeff;
            COMMON_ISP_3aFrameCntInit(pIspChData,nSerialCh);
        }
        iVar2 = 0;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, ch:%u out-of-range!\n","COMMON_ISP_EnableChnCus3A",nSerialCh);
        iVar2 = -1;
    }
    return iVar2;
}

int COMMON_ISP_EnableCus3A(u32 nDevId, uint nSerialCh, Cus3AEnable_t *pEn)
{
    u32 u32IspCus3aFlags;
    MS_U32 stMSU32;
    u32 uCus3aFlag;

    if (nDevId != 0 || nSerialCh > 3)
    {
        ISPMID_ERR("[%s] nDevId[%d] or ch[%d] out-of-range!\n", __FUNCTION__, nDevId, nSerialCh);
        return -1;
    }
    u32IspCus3aFlags = g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh];
    if (((!pEn) || (pEn->bAE == 0)) ||
        (stMSU32 = COMMON_ISP_GetBypassCus3A(0, nSerialCh), stMSU32 & 1))
    {
        g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] = u32IspCus3aFlags & 0xffffffef;
        if (pEn)
            goto next2;
    next:
        g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] =
            g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] & 0xffffffdf;
        if (pEn)
            goto next3;
    }
    else
    {
        g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] = u32IspCus3aFlags | 0x10;
    next2:
        if ((pEn->bAWB == 0) ||
            (stMSU32 = COMMON_ISP_GetBypassCus3A(0, nSerialCh), stMSU32 & 2))
            goto next;
        g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] =
            g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] | 0x20;
    next3:
        if ((pEn->bAF != 0) &&
            (stMSU32 = COMMON_ISP_GetBypassCus3A(0, nSerialCh), !(stMSU32 & 4)))
        {
            uCus3aFlag = g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] | 0x40;
            goto next4;
        }
    }
    uCus3aFlag = g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] & 0xffffffbf;
next4:
    g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] = uCus3aFlag;
    COMMON_ISP_EnableChnCus3A(0, nSerialCh, uCus3aFlag);
    if ((pEn != NULL))
    {
        ISPMID_INFO(KERN_WARNING "[%d][%d] AE=%d, AWB=%d, AF=%d, nFlagCus3A = 0x%02X\n", 0, nSerialCh, (u32)pEn->bAE, (u32)pEn->bAWB, (u32)pEn->bAF, g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh]);
    }
    return 0;
}

int COMMON_ISP_EnableChnInject3aProc(u32 nDevId, u32 nSerialCh, MS_BOOL bInject3aEn)
{
    u32 uVar1;
    int iVar2;
    CommonIspChData_t *pIspChData;

    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
    if ((nDevId == 0) && (nSerialCh < 4))
    {
        if (pIspChData == NULL)
        {
            uVar1 = IspLogGetEn();
            iVar2 = 0;
            if ((uVar1 & 8) != 0)
            {
                CamOsPrintf("\0014Channel is invalid, nDevId[%d]Ch[%d], data:%p\n",0,nSerialCh,NULL);
                iVar2 = 0;
            }
        }
        else
        {
            pIspChData->_bIspInject3aProc = bInject3aEn;
            COMMON_ISP_3aFrameCntInit(pIspChData,nSerialCh);
            iVar2 = 0;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] nDevId[%d] or ch[%d] out-of-range!\n","COMMON_ISP_EnableChnInject3aProc", nDevId,nSerialCh);
        iVar2 = -1;
    }
    return iVar2;
}

int COMMON_ISP_EnableInject3aProcs(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn)
{
    u32 uVar1;
    int iVar2;
    MS_BOOL bInject3aEn;

    if ((nDevId == 0) && (nSerialCh < 4))
    {
        bInject3aEn = 0;
        if ((pEn != NULL) && (bInject3aEn = 0, pEn->bInject3A != 0))
            bInject3aEn = 1;
        g_stCommonIspDev[0]._bIspInject3aProcs[nSerialCh] = bInject3aEn;
        COMMON_ISP_EnableChnInject3aProc(0,nSerialCh,bInject3aEn);
        uVar1 = IspLogGetEn();
        iVar2 = 0;
        if ((uVar1 & 1) != 0)
        {
            CamOsPrintf("[%d][%d] bInject3AEn = %d\n",0,nSerialCh, (u32)g_stCommonIspDev[0]._bIspInject3aProcs[nSerialCh]);
            iVar2 = 0;
        }
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] nDevId[%d] or ch[%d] out-of-range!\n","COMMON_ISP_EnableInject3aProcs", nDevId,nSerialCh);
        iVar2 = -1;
    }
    return iVar2;
}

int COMMON_ISP_Cus3aTriggerEvent(u32 nDevId, u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    char *szFmt;
    u32 u32Val2;
    u32 u32Val3;

    u32Val2 = nDevId;
    u32Val3 = nSerialCh;
    if (nDevId == 0 && nSerialCh < 4)
    {
        if (g_stCommonIspDev[0]._pIspChDatas[nSerialCh])
        {
            u32Val2 = nSerialCh;
            COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(g_stCommonIspDev[0]._pIspChDatas[nSerialCh], eType, bEn);
            if ((IspLogGetEn() & 8) != 0)
            {
                CamOsPrintf(KERN_WARNING "[%d][%d] Trigger Algo Event, type: %u en: %d\n", 0, nSerialCh, eType, (u32)bEn);
                return 0;
            }
            return 0;
        }
        if (!(IspLogGetEn() & 2))
        {
            return -1;
        }
        szFmt = "[%s] nDev:%u, nCh:%u channel data not exist!\n";
        nDevId = 0;
    }
    else
    {
        if (!(IspLogGetEn() & 2))
        {
            return -1;
        }
        szFmt = "[%s] nDevId[%d] or ch[%d] out-of-range!\n";
    }
    CamOsPrintf(szFmt, __FUNCTION__, nDevId, nSerialCh, u32Val2, u32Val3);
    return -1;
}

CameraPixelFmtDomain_e COMMON_ISP_MiPixelFormatToDomain(MI_SYS_PixelFormat_e eFmt, MI_SYS_DataPrecision_e eDataPrecision, MHalIspTopInputMode_e eInputMode, MS_U32 u32DmaFbcEn)
{
    CameraPixelFmtDomain_e CVar1;

    if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        CVar1 = eCameraPixelFmtDomain_NV12;
    LAB_600353f2:
        if (u32DmaFbcEn == 0)
            return CVar1;
        if (eInputMode == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE)
            goto LAB_600353fc;
    }
    else
    {
        if (eFmt < E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
        {
            if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
            LAB_6003540e:
                CVar1 = eCameraPixelFmtDomain_YUYV;
                goto LAB_600353f2;
            }
        }
        else if (eFmt - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3)
            goto LAB_6003540e;
        if (eFmt - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE < 0x3c)
        {
            if (eDataPrecision - E_MI_SYS_DATA_PRECISION_10BPP < 4)
            {
                static const s8 as8Domain[] = {eCameraPixelFmtDomain_Bayer10BPP, eCameraPixelFmtDomain_Bayer12BPP, eCameraPixelFmtDomain_Bayer16BPP, eCameraPixelFmtDomain_Bayer16BPP};

                CVar1 = as8Domain[eDataPrecision - E_MI_SYS_DATA_PRECISION_10BPP];
            }
            else
                CVar1 = eCameraPixelFmtDomain_Bayer8BPP;
            goto LAB_600353f2;
        }
        if (u32DmaFbcEn == 0)
            return eCameraPixelFmtDomain_Bayer16BPP;
        CVar1 = eCameraPixelFmtDomain_BayerFbc12;
        if (eInputMode == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE)
            return eCameraPixelFmtDomain_BayerFbc12;
    }
    if (eInputMode != E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DSP_MODE)
        return CVar1;
LAB_600353fc:
    if ((u32)(CVar1 + eCameraPixelFmtDomain_Invalid) < 2)
        CVar1 = eCameraPixelFmtDomain_BayerFbc12;
    return CVar1;
}

CameraBayerID_e COMMON_ISP_MiPixelFormatToBayerId(MI_SYS_PixelFormat_e eFmt)
{
    u32 u32Mod0;
    CameraBayerID_e stCameraBayerIDe;

    if (eFmt - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE < 0x3c)
    {
        u32Mod0 = (u32)(eFmt - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % (u32)(12);
        stCameraBayerIDe = u32Mod0;
    }
    else
    {
        stCameraBayerIDe = eCamerBayerID_RG;
    }
    return stCameraBayerIDe;
}

CameraYuvOrder_e COMMON_ISP_MiPixelFormatToYuvOrder(MI_SYS_PixelFormat_e eFmt, MS_BOOL *pSwapYC, MS_BOOL *pSwapUV)
{
    CameraYuvOrder_e stCameraYuvOrdere;

    if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
    {
        if (pSwapYC != NULL && pSwapUV != NULL)
        {
            *pSwapYC = 0x01;
            *pSwapUV = 0x01;
        }
        return E_CAMERA_YUV422_YVYU;
    }
    if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        if (pSwapYC != NULL && pSwapUV != NULL)
        {
            *pSwapYC = 0;
            *pSwapUV = 0x01;
        }
        stCameraYuvOrdere = E_CAMERA_YUV422_VYUY;
    }
    else
    {
        if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            if (pSwapYC != NULL && pSwapUV != NULL)
            {
                *pSwapYC = 0;
                *pSwapUV = 0;
            }
            return E_CAMERA_YUV422_UYVY;
        }
        stCameraYuvOrdere = E_CAMERA_YUV422_YUYV;
        if (pSwapYC)
        {
            if (pSwapUV)
            {
                *pSwapYC = 0x01;
                *pSwapUV = 0;
                return E_CAMERA_YUV422_YUYV;
            }
            return E_CAMERA_YUV422_YUYV;
        }
    }
    return stCameraYuvOrdere;
}

MS_U32 COMMON_ISP_MHalSensorBindIdToIspSensorBindId(MHalVpeSensorID_e eMHalSensorBindId)
{
    MS_U32 stMSU32;

    if ((int)eMHalSensorBindId < 1)
    {
        stMSU32 = -1;
    }
    else
    {
        stMSU32 = eMHalSensorBindId - E_MHAL_VPE_SENSOR0;
    }
    return stMSU32;
}

void COMMON_ISP_InitChnSensor(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId)
{
    MS_BOOL MVar1;
    MS_U32 MVar2;
    u32 uVar3;
    MI_S32 MVar4;
    u32 uVar5;
    SensorBayerID_e SVar6;
    SensorDataPrec_e SVar7;
    SensorBayerID_e eIspOpenAttrBayerIdToSensorBayerId[12];

    if ((pstCommonIspChnRes != NULL) && (pIspChData != NULL))
    {
        MVar2 = COMMON_ISP_MHalSensorBindIdToIspSensorBindId(pstCommonIspChnRes->stMhalIspInputCfg.eSensorBind);
        pIspChData->_uIspSensorBindId = MVar2;
        uVar5 = pstCommonIspChnRes->stMhalIspInputCfg.eBindWdma - E_MHAL_VPE_BIND_WDMA0;
        if (0x1f < uVar5)
            uVar5 = 0xffffffff;
        pIspChData->_uIspWdmaBindId = uVar5;
        MVar1 = COMMON_ISP_SensorBindExist(MVar2);
        if (MVar1 == 0)
        {
            uVar5 = 0xffffffff;
        }
        else
            uVar5 = pIspChData->_uIspWdmaBindId;
        pIspChData->_uIspWdmaBindId = uVar5;
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1f) < 0)
            CamOsPrintf("[%s] DevId=%d, ChnId=%d, SensorBindId=0x%x, WdmaBindId=0x%x\n", "COMMON_ISP_InitChnSensor",pIspChData->_uIspDevId,pIspChData->_uIspChnId, pIspChData->_uIspSensorBindId,pIspChData->_uIspWdmaBindId);
        MVar2 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
        pIspChData->_u32IspSnrMinGainInfo = 0;
        pIspChData->_u32IspSnrMaxGainInfo = 0;
        pIspChData->_stIspSnrShutterInfo.length = 0;
        pIspChData->_stIspSnrShutterInfo.max = 0x13de4355;
        pIspChData->_stIspSnrShutterInfo.min = 0x775c;
        pIspChData->_stIspSnrShutterInfo.step = 0x775c;
        pIspChData->_u32IspSnrFpsInfo = 0x1e;
        if ((MVar2 == 0xffffffff) || (MVar1 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId), MVar1 == 0))
        {
            CamOsMemset(&pIspChData->_stIspSnrInfo,0,0x90);
            HalIspIsp12SclEnable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,0);
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("[%s] Line:%d, DrvSensorGetXXX NG! nVifCh = %d\n","COMMON_ISP_InitChnSensor", 0x1782,MVar2);
        }
        else
        {
            MVar4 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn (MVar2,&pIspChData->_stIspSnrInfo);
            if (((MVar4 != 0) || (MVar4 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetFPS (pIspChData->_uIspSensorBindId,&pIspChData->_u32IspSnrFpsInfo), MVar4 != 0)) && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1f) < 0))
                CamOsPrintf("[%s] Line:%d, DrvSensorGetXXX FAIL! nVifCh = %d\n","COMMON_ISP_InitChnSensor", 0x175a,MVar2);
            pIspChData->_stIspSnrShutterInfo.min = pIspChData->_stIspSnrInfo.u32AEShutter_min;
            pIspChData->_stIspSnrShutterInfo.max = pIspChData->_stIspSnrInfo.u32AEShutter_max;
            pIspChData->_stIspSnrShutterInfo.step = pIspChData->_stIspSnrInfo.u32AEShutter_step;
            pIspChData->_u32IspSnrMinGainInfo = pIspChData->_stIspSnrInfo.u32AEGain_min;
            pIspChData->_u32IspSnrMaxGainInfo = pIspChData->_stIspSnrInfo.u32AEGain_max;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("SrInfo: PadId=%d, W=%d, H=%d, MaxF=%d, MinF=%d\n", pIspChData->_stIspSnrInfo.nSNRPadID,pIspChData->_stIspSnrInfo.nWidth, pIspChData->_stIspSnrInfo.nHeight,pIspChData->_stIspSnrInfo.nMaxFps, pIspChData->_stIspSnrInfo.nMinFps);
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("SrInfo: Bayer=%d, RgbIr=%d, DataPre=%d, Shutter=%d, Gain=%d, CGain=%d\n", pIspChData->_stIspSnrInfo.eBayerID,pIspChData->_stIspSnrInfo.eRGBIRID, pIspChData->_stIspSnrInfo.eDataPrec,pIspChData->_stIspSnrInfo.u32ShutterUs, pIspChData->_stIspSnrInfo.u32SensorGainX1024, pIspChData->_stIspSnrInfo.u32CompGain);
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("SrInfo: YuvOrder=%d, RgbOrYuv=%d\n",pIspChData->_stIspSnrInfo.eYuvOder, (u32)pIspChData->_stIspSnrInfo.u8RgbOrYuv);
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("Shutter: Length=%d, Max=%d, Min=%d, Step=%d\n", pIspChData->_stIspSnrShutterInfo.length,pIspChData->_stIspSnrShutterInfo.max ,pIspChData->_stIspSnrShutterInfo.min,pIspChData->_stIspSnrShutterInfo.step) ;
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("Ae: Min=%d, Max=%d, Fps=%d, uIspVifCh=%d\n",pIspChData->_u32IspSnrMinGainInfo, pIspChData->_u32IspSnrMaxGainInfo,pIspChData->_u32IspSnrFpsInfo,MVar2);
        }
        pIspChData->_stIspSnrInfo.nMaxFps = 0x1e;
        pIspChData->_stIspSnrInfo.nMinFps = 5;
        pIspChData->_stIspSnrInfo.nWidth = u32InWidth;
        pIspChData->_stIspSnrInfo.nHeight = u32InHeight;
        eIspOpenAttrBayerIdToSensorBayerId[0] = E_SENSOR_BAYER_RG;
        eIspOpenAttrBayerIdToSensorBayerId[1] = E_SENSOR_BAYER_GR;
        eIspOpenAttrBayerIdToSensorBayerId[2] = E_SENSOR_BAYER_BG;
        eIspOpenAttrBayerIdToSensorBayerId[3] = E_SENSOR_BAYER_GB;
        eIspOpenAttrBayerIdToSensorBayerId[4] = E_SENSOR_BAYER_BG;
        eIspOpenAttrBayerIdToSensorBayerId[5] = E_SENSOR_BAYER_GB;
        eIspOpenAttrBayerIdToSensorBayerId[6] = E_SENSOR_BAYER_BG;
        eIspOpenAttrBayerIdToSensorBayerId[7] = E_SENSOR_BAYER_GB;
        eIspOpenAttrBayerIdToSensorBayerId[8] = E_SENSOR_BAYER_GR;
        eIspOpenAttrBayerIdToSensorBayerId[9] = E_SENSOR_BAYER_RG;
        eIspOpenAttrBayerIdToSensorBayerId[10] = E_SENSOR_BAYER_GR;
        eIspOpenAttrBayerIdToSensorBayerId[0xb] = E_SENSOR_BAYER_RG;
        if (eBayerId == eCamerBayerID_Invalid)
        {
            SVar6 = E_SENSOR_BAYER_RG;
        }
        else
            SVar6 = eIspOpenAttrBayerIdToSensorBayerId[eBayerId];
        pIspChData->_stIspSnrInfo.eBayerID = SVar6;
        switch (ePixelFmtDomain)
        {
            case eCameraPixelFmtDomain_Bayer8BPP:
                SVar7 = E_SENSOR_FMT_RGB_BAYER8;
                break;
            case eCameraPixelFmtDomain_Bayer10BPP:
                SVar7 = E_SENSOR_FMT_RGB_BAYER10;
                break;
            case eCameraPixelFmtDomain_Bayer12BPP:
            case eCameraPixelFmtDomain_BayerFbc12:
                SVar7 = E_SENSOR_FMT_RGB_BAYER12;
                break;
            case eCameraPixelFmtDomain_Bayer16BPP:
                SVar7 = E_SENSOR_FMT_RGB_BAYER16;
                break;
            default:
                goto LAB_60035816;
        }
        pIspChData->_stIspSnrInfo.eDataPrec = SVar7;
    }
    LAB_60035816:;
}

int COMMON_ISP_InitChnFmt(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId, CameraYuvOrder_e eYuvOrder, MS_U32 u32AllocFailStatus)
{
    MS_BOOL MVar1;
    MI_U32 MVar2;
    MHalIspTopInputMode_e MVar3;
    u32 uVar4;
    MI_ISP_HDRType_e MVar5;
    IspRunMode_e IVar6;
    int iVar7;
    MS_U32 nDevId;
    MS_U32 nCh;

    nDevId = pstCommonIspChnRes->u32MhalDevId;
    nCh = pstCommonIspChnRes->u32MhalChnId;
    *(u32 *)&pIspChData->_u64IspFrameCount = (u32)(g_stCommonIspDev[nDevId]._bIspInject3aProcs[nCh] != 0);
    *(u32 *)((int)&pIspChData->_u64IspFrameCount + 4) = 0;
    MVar1 = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
    if (MVar1 != 0)
    {
        *(u32 *)&pIspChData->_u64IspFrameCount = 1;
        *(u32 *)((int)&pIspChData->_u64IspFrameCount + 4) = 0;
    }
    MVar3 = pstCommonIspChnRes->stMhalIspInputCfg.eInput;
    if (MVar3 == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE)
    {
        MVar5 = pstCommonIspChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode;
        if ((MVar5 == E_MI_ISP_HDR_TYPE_OFF) || (MVar5 == E_MI_ISP_HDR_TYPE_COMP))
        {
            IVar6 = eIspRunMode_FrameModeNoHDR;
        }
        else
            IVar6 = eIspRunMode_FrameModeHDR;
    LAB_60035a6e:
        pIspChData->_eIspRunMode = IVar6;
    LAB_60035a8c:
        iVar7 = 0;
    }
    else
    {
        iVar7 = 0;
        if (MVar3 == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
        {
            switch (pstCommonIspChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode)
            {
                case E_MI_ISP_HDR_TYPE_OFF:
                case E_MI_ISP_HDR_TYPE_COMP:
                    pIspChData->_eIspRunMode = eIspRunMode_RealTimeModeNoHDR;
                    goto LAB_60035a8c;
                case E_MI_ISP_HDR_TYPE_VC:
                case E_MI_ISP_HDR_TYPE_DOL:
                case E_MI_ISP_HDR_TYPE_LI:
                case E_MI_ISP_HDR_TYPE_DCG:
                    IVar6 = eIspRunMode_RealTimeModeHDR;
                    goto LAB_60035a6e;
                default:
                    pIspChData->_eIspRunMode = eIspRunMode_RealTimeModeNoHDR;
                    uVar4 = IspLogGetEn();
                    if ((int)(uVar4 << 0x1e) < 0)
                        CamOsPrintf("HDR mode %d not supported.\n", pstCommonIspChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode);
            }
        }
        else
        {
            if (MVar3 == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE)
            {
                pIspChData->_eIspRunMode = eIspRunMode_FrameModeYuv;
                goto LAB_600358d2;
            }
            pIspChData->_eIspRunMode = eIspRunMode_RealTimeModeNoHDR;
        }
        iVar7 = 0xff;
    }
LAB_600358d2:
    pIspChData->stHdrCfg.eHDRMode = pstCommonIspChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode;
    pIspChData->_u32IspPipeAction = 0;
    pIspChData->_uIsp3dnrLevel = pstCommonIspChnRes->stMhalIspInputCfg.u323DNRLevel;
    pIspChData->_u32IspPipeAction = 2;
    pIspChData->_eIspRotationType = pstCommonIspChnRes->stMhalIspRotCfg.enRotType;
    pIspChData->_u32IspRotationMaxFps = pstCommonIspChnRes->stMhalIspRotCfg.u32MaxFps;
    pIspChData->_bIspRotationExtraEn = (MS_BOOL)pstCommonIspChnRes->stMhalIspRotCfg.u32ExtraEn;
    pIspChData->_stIspRotCfgParam.u32RotAction = pIspChData->_stIspRotCfgParam.u32RotAction | 1;
    pIspChData->_eIspOpenPixelFmtDomain = ePixelFmtDomain;
    pIspChData->_eIspOpenBayerId = eBayerId;
    pIspChData->_eIspOpenYuvOrder = eYuvOrder;
    pIspChData->_u32CountSkip3a = 0;
    pIspChData->u32DoAeCount = 0;
    pIspChData->_u32IspPipeAction = 0x13;
    if ((int)g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] < 0)
    {
        uVar4 = g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] & 0x7fffffff;
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = uVar4;
    }
    else
        uVar4 = pIspChData->_uIspCtrlFlag;
    MVar1 = COMMON_ISP_IsYuv(ePixelFmtDomain,pIspChData);
    MVar2 = pIspChData->_stIspSnrInfo.nAEShutterDelay;
    if (MVar1 != 0)
        uVar4 = 0;
    pIspChData->_uIspCtrlFlag = uVar4;
    if (MVar2 == 0)
        pIspChData->_uIspCtrlFlag = uVar4 & 0xffffffef;
    MVar1 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
    if ((MVar1 == 0) && (g_stCommonIspDev[nDevId]._bIspInject3aProcs[nCh] == 0))
        pIspChData->_uIspCtrlFlag = pIspChData->_uIspCtrlFlag & 0xffffff8f;
    if ((int)pstCommonIspChnRes->stMhalIspInputCfg.eSensorBind < 0)
        pIspChData->_uIspCtrlFlag = pIspChData->_uIspCtrlFlag | 0x70;
    MVar1 = COMMON_ISP_IsYuv(ePixelFmtDomain,pIspChData);
    COMMON_ISP_SetBypassCus3A(nDevId,nCh,7,MVar1);
    MVar1 = COMMON_ISP_IsYuv(ePixelFmtDomain,pIspChData);
    if (MVar1 != 0)
        g_stCommonIspDev[nDevId]._uIspCus3aFlags[nCh] = 0;
    if ((u32AllocFailStatus & 0x800) != 0)
    {
        uVar4 = pIspChData->_uIspCtrlFlag & 0xffffff8f;
        pIspChData->_uIspCtrlFlag = uVar4;
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = uVar4 | 0x80000000;
    }
    if ((u32AllocFailStatus & 0x400) != 0)
    {
        uVar4 = pIspChData->_uIspCtrlFlag & 0xfffffff3;
        pIspChData->_uIspCtrlFlag = uVar4;
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = uVar4 | 0x80000000;
    }
    if ((u32AllocFailStatus & 0x20) != 0)
    {
        uVar4 = pIspChData->_uIspCtrlFlag;
        pIspChData->_uIspCtrlFlag = uVar4 | 0x100;
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = uVar4 | 0x80000100;
    }
    if ((u32AllocFailStatus & 4) != 0)
        pIspChData->_eIspRotationType = eIspRotationType_0;
    if ((u32AllocFailStatus & 0x10) != 0)
        pIspChData->_uIsp3dnrLevel = 0;
    if ((u32AllocFailStatus & 2) != 0)
    {
        pIspChData->_eIspRunMode = eIspRunMode_RealTimeModeNoHDR;
        pIspChData->stHdrCfg.eHDRMode = eIspHdrType_OFF;
    }
    return iVar7;
}

int COMMON_ISP_GetIspDeviceMapByWdmaId(MS_U32 nVpeBindWdmaId, MS_U32 *pu32IspDevId)
{
    *pu32IspDevId = 0;
    if ((nVpeBindWdmaId < 12) && (g_u32Wdma2IspDevIdMap[nVpeBindWdmaId] - 1 < 2))
    {
        *pu32IspDevId = g_u32Wdma2IspDevIdMap[nVpeBindWdmaId] - 1;
        return 0;
    }
    return -1;
}

MS_BOOL COMMON_ISP_Close(MS_U32 uDevId, MS_U32 uChnId)
{
    MS_BOOL MVar1;
    u32 uVar2;
    DRV_ISP_HANDLE pvVar3;
    MS_U32 v4;
    IspCloseState_e eIspCloseState;
    int iVar4;
    CommonIspChData_t *pCVar5;

    if ((uDevId != 0) || (3 < uChnId))
    {
        uVar2 = IspLogGetEn();
        if ((uVar2 & 2) != 0)
        {
            CamOsPrintf("[%s] ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_Close",uDevId,uChnId);
            return 0;
        }
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    pvVar3 = COMMON_ISP_GetDrvHnd(0);
    if (pvVar3 != (DRV_ISP_HANDLE)0x0)
    {
        pCVar5 = g_stCommonIspDev[0]._pIspChDatas[uChnId];
        if (pCVar5 == NULL)
        {
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
                CamOsPrintf("%s channel %u already closed\n","COMMON_ISP_Close",uChnId);
        }
        else
        {
            COMMON_ISP_CmdqPreSwitchMode(pCVar5->_uIspDevId,NULL,E_ISP_CMDQ_IF_CB_RIU);
            v4 = COMMON_ISP_ChnOpenedNum(pCVar5->_uIspDevId);
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1f) < 0)
            {
                uVar2 = DRV_ISP_VifGetInputMask(g_stDrvIspHnd + pCVar5->_uIspDevId);
                CamOsPrintf("\n===== [%s] begin dev%d chn%d ===== VifMask:%x, PreOpen:%d\n", "COMMON_ISP_Close",0,uChnId,uVar2,v4);
            }
            COMMON_ISP_UnRegisterCallbackAPI(pCVar5);
            MVar1 = COMMON_ISP_IsRealtimeMode(pCVar5->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
            if ((MVar1 == 0) && (1 < v4))
            {
            LAB_60036ea2:
                eIspCloseState = E_ISP_CLOSE_STATE_DISABLE;
            }
            else
            {
                COMMON_ISP_MaskIspInput(pCVar5->_uIspDevId,pCVar5,0xffffffff,1,0);
                COMMON_ISP_CmdqReset(pCVar5->_uIspDevId,1);
                COMMON_ISP_CmdqDeInit(pCVar5->_uIspDevId);
                IspFrameCtxtRingBufFlush(g_stCommonIspDev[pCVar5->_uIspDevId].hProcFrameQueueHnd);
                DRV_ISP_WORK_ThreadWqFlush(pCVar5->_uIspDevId);
                MVar1 = COMMON_ISP_IsRealtimeMode(pCVar5->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                if (MVar1 == 0)
                {
                    if (v4 < 2)
                        goto LAB_60036f18;
                    goto LAB_60036ea2;
                }
                if (1 < v4)
                    goto LAB_60036ea2;
                COMMON_ISP_CmdqReleaseService(pCVar5->_uIspDevId);
            LAB_60036f18:
                eIspCloseState = E_ISP_CLOSE_STATE_DESTROY;
            }
            COMMON_ISP_ChnClose(pCVar5,eIspCloseState);
            if (v4 < 2)
            {
                iVar4 = 0;
                goto LAB_60036e2a;
            }
            pCVar5 = COMMON_ISP_GetProcChData(NULL,1);
            if (pCVar5 != NULL)
            {
                iVar4 = 0;
                pCVar5->_u32IspPipeAction = 0x13;
                pCVar5->_stIspRotCfgParam.u32RotFrameCount = 0;
                pCVar5->_stIspRotCfgParam.u32RotAction = 3;
                g_stCommonIspDev[0]._uIspCurSerialCh = pCVar5->_uIspChnId;
                COMMON_ISP_CmdqPreSwitchMode(pCVar5->_uIspDevId,g_stCommonIspDev[pCVar5->_uIspDevId]._pstIspLocalCmdqHnd, E_ISP_CMDQ_IF_CB_RIU);
                COMMON_ISP_FullConfig(pCVar5,E_ISP_STATE_INIT);
                COMMON_ISP_MaskIspInput(pCVar5->_uIspDevId,pCVar5,0,0,1);
                goto LAB_60036e2a;
            }
            uVar2 = IspLogGetEn();
            if ((int)(uVar2 << 0x1e) < 0)
                CamOsPrintf("%s Next channel was not found\n","COMMON_ISP_Close");
        }
    }
    iVar4 = 0xff;
LAB_60036e2a:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return iVar4 == 0;
}

MS_BOOL COMMON_ISP_Reset(MS_U32 uDevId)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;

    if (uDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        iVar3 = DRV_ISP_Reset(0);
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        MVar1 = iVar3 == 0;
    }
    else
    {
        uVar2 = IspLogGetEn();
        MVar1 = (MS_BOOL)(uVar2 & 2);
        if ((uVar2 & 2) != 0)
        {
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n","COMMON_ISP_Reset",uDevId);
            MVar1 = 0;
        }
    }
    return MVar1;
}

MS_S32 COMMON_ISP_PmPreSuspend(MI_U32 uIspDevId, MI_BOOL bEnWaitProcDone)
{
    MS_BOOL MVar1;
    u32 uVar2;
    MS_S32 MVar3;
    int iVar4;
    CommonIspChData_t *pCVar5;
    int iVar6;
    CommonIspChData_t **ppCVar7;

    if (uIspDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("#### [%s] start ####\n","COMMON_ISP_PmPreSuspend");
        COMMON_ISP_CmdqPreSwitchMode(0,NULL,E_ISP_CMDQ_IF_CB_RIU);
        iVar4 = 0;
        ppCVar7 = g_stCommonIspDev[0]._pIspChDatas;
        do
        {
            pCVar5 = *ppCVar7;
            if ((((pCVar5 != NULL) && (pCVar5->_bIspChnEn != 0)) && (MVar1 = COMMON_ISP_IsRealtimeMode(pCVar5->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID), MVar1 != 0)) && (COMMON_ISP_MaskIspInput (pCVar5->_uIspDevId,NULL,0xffffffff,1,1), bEnWaitProcDone != 0))
            {
                iVar6 = 0x3e9;
                while ((MVar1 = HalIspGetInputMask(g_stDrvIspHnd[0].hHalIspHnd,0), MVar1 == 0 && (iVar6 = iVar6 + -1, iVar6 != 0)))
                    CamOsMsSleep(1);
            }
            iVar4 = iVar4 + 1;
            ppCVar7 = ppCVar7 + 1;
        } while (iVar4 != 4);
        g_stCommonIspDev[0].bIspSuspendStatus = 1;
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("#### [%s] end ####\n","COMMON_ISP_PmPreSuspend");
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        MVar3 = 1;
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n","COMMON_ISP_PmPreSuspend",uIspDevId);
        MVar3 = 0;
    }
    return MVar3;
}

MS_S32 COMMON_ISP_PmExitSuspend(MI_U32 uIspDevId)
{
    MS_S32 stMSS32;
    CommonIspChData_t *pVal;
    int i;
    CommonIspChData_t **ppIspChDatas;

    if (!uIspDevId)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        ISPMID_DBG("#### [%s] start ####\n", __FUNCTION__);
        COMMON_ISP_CmdqPreSwitchMode(0, NULL, E_ISP_CMDQ_IF_CB_RIU);
        i = 0;
        ppIspChDatas = g_stCommonIspDev[0]._pIspChDatas;
        do
        {
            pVal = *ppIspChDatas;
            if (pVal != NULL && pVal->_bIspChnEn != 0)
            {
                COMMON_ISP_MaskIspInput(pVal->_uIspDevId, NULL, -1, 0, 0x01);
            }
            i++;
            ppIspChDatas++;
        } while (i != 0x4);
        g_stCommonIspDev[0].bIspSuspendStatus = 0;
        ISPMID_DBG("#### [%s] end ####\n", __FUNCTION__);
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        stMSS32 = 1;
    }
    else
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, uIspDevId);
        stMSS32 = 0;
    }
    return stMSS32;
}

MS_S32 COMMON_ISP_PmSuspend(MI_U32 uIspDevId)
{
    MS_BOOL MVar1;
    u32 uVar2;
    MS_S32 MVar3;
    int iVar4;
    char *p0;
    MS_U32 MVar5;
    int iVar6;
    CommonIspChData_t *pCVar7;
    MS_U32 uDevId;
    u32 uVar8;
    u32 uVar9;
    CommonIspChData_t **ppCVar10;
    MI_BOOL bVar11;
    u32 frmInitCnt;
    u32 frmDoneCnt;

    if (uIspDevId != 0)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n","COMMON_ISP_PmSuspend",uIspDevId);
        MVar3 = 0;
        goto LAB_60037196;
    }
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1f) < 0)
        CamOsPrintf("[%s] wait work S\n","COMMON_ISP_PmSuspend");
    iVar6 = 1000;
    while (iVar4 = DRV_ISP_WORK_ThreadWqStatusNumWorks(0), iVar4 != 0)
    {
        bVar11 = iVar6 == 0;
        iVar6 = iVar6 + -1;
        if (bVar11)
            goto LAB_600371d8;
        CamOsMsSleep(1);
    }
    if (iVar6 == 0)
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            p0 = "[%s] wait work E timeout\n";
        LAB_600371fe:
            CamOsPrintf(p0,"COMMON_ISP_PmSuspend");
        }
    }
    else
    {
    LAB_600371d8:
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
        {
            p0 = "[%s] wait work E\n";
            goto LAB_600371fe;
        }
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    HalIspWorkingStatus(g_stDrvIspHnd[0].hHalIspHnd,&frmInitCnt,&frmDoneCnt);
    uVar2 = IspLogGetEn();
    uVar9 = frmDoneCnt;
    uVar8 = frmInitCnt;
    if ((int)(uVar2 << 0x1f) < 0)
    {
        uVar2 = DRV_ISP_VifGetInputMask(g_stDrvIspHnd);
        CamOsPrintf("#### [%s] start (%d,%d) VifMask:%x ####\n","COMMON_ISP_PmSuspend",uVar8,uVar9,uVar2 );
    }
    COMMON_ISP_CmdqPreSwitchMode(0,NULL,E_ISP_CMDQ_IF_CB_RIU);
    iVar6 = 0;
    ppCVar10 = g_stCommonIspDev[0]._pIspChDatas;
    do
    {
        pCVar7 = *ppCVar10;
        if ((pCVar7 != NULL) && (pCVar7->_bIspChnEn != 0))
        {
            pCVar7->_uIspCurSensorFID = 0;
            pCVar7->_uIspLastSensorFID = 0;
            pCVar7->nIspImageStoreCounter = 0;
            pCVar7->nIspImageStoreRdmaCounter = 0;
            pCVar7->u32ApplyIQFsCnt = 0;
            pCVar7->u32ApplyIQFsLostCnt = 0;
            pCVar7->u32ApplyDGainCnt = 0;
            pCVar7->u32ApplyDGainLostCnt = 0;
            pCVar7->u32MloadProcCnt = 0;
            pCVar7->u32MloadLostCnt = 0;
            pCVar7->_u32IspPipeAction = pCVar7->_u32IspPipeAction | 0x10;
            if (frmInitCnt == frmDoneCnt)
            {
                MVar1 = COMMON_ISP_IsRealtimeMode(pCVar7->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                if (MVar1 != 0)
                {
                    uDevId = pCVar7->_uIspDevId;
                    MVar5 = COMMON_ISP_ChnOpenedNum(uDevId);
                    if (MVar5 == 1)
                    {
                        DRV_ISP_TnrRingChnSwitch(g_stDrvIspHnd + uDevId,pCVar7->_uIspChnId);
                        DRV_ISP_TnrRingChnRingUpdateFromHw(g_stDrvIspHnd + pCVar7->_uIspDevId,&pCVar7->_stIspMotCfgAttr, pCVar7->_stIspDnrCfgAttr.eCompressLevel);
                    }
                }
            }
            else
            {
                uVar2 = IspLogGetEn();
                if ((int)(uVar2 << 0x1e) < 0)
                    CamOsPrintf("#### [%s] Incomplete frame RECOVERY (%d,%d) ####\n","COMMON_ISP_PmSuspend", frmInitCnt,frmDoneCnt);
                pCVar7->_u32IspPipeAction = pCVar7->_u32IspPipeAction | 2;
            }
            IspFrameCtxtRingBufFlush(g_stCommonIspDev[pCVar7->_uIspDevId].hProcFrameQueueHnd);
            DRV_ISP_WORK_ThreadWqFlush(pCVar7->_uIspDevId);
            HalIspDisableInt(g_stDrvIspHnd[pCVar7->_uIspDevId].hHalIspHnd);
            HalIspIrqClearCounter(0);
            COMMON_ISP_CmdqReset(pCVar7->_uIspDevId,0);
        }
        iVar6 = iVar6 + 1;
        ppCVar10 = ppCVar10 + 1;
    } while (iVar6 != 4);
    DRV_ISP_PowerOff(0,g_stDrvIspHnd,0);
    uVar8 = 0;
    do
    {
        uVar9 = uVar8 + 1;
        DRV_ISP_CLK_ClkOnOff(uVar8,0);
        uVar8 = uVar9;
    } while (uVar9 != 4);
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1f) < 0)
        CamOsPrintf("#### [%s] end ####\n","COMMON_ISP_PmSuspend");
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    MVar3 = 1;
LAB_60037196:
    return MVar3;
}

MS_S32 COMMON_ISP_PmResume(MI_U32 uIspDevId)
{
    MS_BOOL bIsRealtimeMode;
    u32 uVar1;
    u32 uVar2;
    int iVar3;
    u8 *puVar4;
    u32 uVar5;
    CommonIspChData_t *pIspChData;
    int iVar6;
    int v1;
    CommonIspChData_t **ppCVar7;

    if (uIspDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        uVar2 = DRV_ISP_CLK_GetPreClkRate();
        DRV_ISP_CLK_SetRate(0,uVar2);
        uVar2 = 0;
        do
        {
            uVar5 = uVar2 + 1;
            DRV_ISP_CLK_ClkOnOff(uVar2,1);
            uVar2 = uVar5;
        } while (uVar5 != 4);
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("#### [%s] start ####\n","COMMON_ISP_PmResume");
        COMMON_ISP_CmdqPreSwitchMode(0,NULL,E_ISP_CMDQ_IF_CB_RIU);
        DRV_ISP_InitHw(g_stDrvIspHnd);
        HalIspInitSwIfWdma(g_stDrvIspHnd[0].hHalIspHnd);
        HalIspEnableInt(g_stDrvIspHnd[0].hHalIspHnd);
        iVar6 = 0;
        DRV_ISP_ClrCmdqIrq(g_stDrvIspHnd,1);
        v1 = 0;
        DRV_ISP_ClrCmdqIrq(g_stDrvIspHnd,0x100000);
        DRV_ISP_ClrCmdqIrq(g_stDrvIspHnd,4);
        DRV_ISP_PowerOn(0,g_stDrvIspHnd,0);
        ppCVar7 = g_stCommonIspDev[0]._pIspChDatas;
        do
        {
            pIspChData = *ppCVar7;
            if ((pIspChData != NULL) && (pIspChData->_bIspChnEn != 0))
            {
                iVar3 = 0;
                puVar4 = pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tIsp.dirty;
                do
                {
                    iVar3 = iVar3 + 1;
                    *puVar4 = 1;
                    puVar4 = puVar4 + 1;
                } while (iVar3 != 0x3e);
                iVar3 = COMMON_ISP_FullConfig(pIspChData,E_ISP_STATE_INIT);
                if (iVar3 == -1)
                {
                    iVar6 = 0xff;
                    goto LAB_60037490;
                }
                bIsRealtimeMode = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                if (bIsRealtimeMode != 0)
                    COMMON_ISP_AeAwbIntsIssueWorkaround(pIspChData,bIsRealtimeMode);
                v1 = v1 + 1;
            }
            iVar6 = iVar6 + 1;
            ppCVar7 = ppCVar7 + 1;
        } while (iVar6 != 4);
        iVar6 = 0;
    LAB_60037490:
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("#### [%s] Cnt=%d end ####\n","COMMON_ISP_PmResume",v1);
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        uVar1 = (u32)(iVar6 == 0);
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n","COMMON_ISP_PmResume",uIspDevId);
        uVar1 = 0;
    }
    return uVar1;
}

HAL_ISP_HANDLE COMMON_ISP_GetHalHnd(MS_U32 uDevId)
{
    return g_stDrvIspHnd[uDevId].hHalIspHnd;
}

DRV_ISP_HANDLE COMMON_ISP_GetDrvHnd(MS_U32 uDevId)
{
    return g_stDrvIspHnd + uDevId;
}

MS_BOOL COMMON_ISP_IsHdrType(MI_ISP_HDRType_e eHdrType)
{
    if (eHdrType < E_MI_ISP_HDR_TYPE_COMPVS)
        return eHdrType != E_MI_ISP_HDR_TYPE_OFF;
    return eHdrType == E_MI_ISP_HDR_TYPE_DCG;
}

MS_BOOL COMMON_ISP_IsHdrDcgType(MI_ISP_HDRType_e eHdrType)
{
    return eHdrType == E_MI_ISP_HDR_TYPE_DCG;
}

MS_BOOL COMMON_ISP_IsSync3aMode(CameraChGroup_e eSync3aGroup)
{
    return eSync3aGroup != E_CAMERA_GROUP_NONE;
}

MS_BOOL COMMON_ISP_IsSameSync3aGroup(CameraChGroup_e eSync3aGroup, CommonIspChData_t *pIspChData)
{
    if ((pIspChData != NULL) && (pIspChData->_bIspChnEn != 0))
        return pIspChData->eSync3aGroupId == eSync3aGroup;
    return 0;
}

void COMMON_ISP_Sync3aInit(CommonIspChData_t *pIspChData, CameraChGroup_e eChGroup, CameraSync3AType_e eSync3aType)
{
    u32 uVar1;

    if (E_CAMERA_GROUP_ID3 < eChGroup)
        eChGroup = E_CAMERA_GROUP_NONE;
    pIspChData->eSync3aGroupId = eChGroup;
    pIspChData->eSync3aType = eSync3aType;
    if (eChGroup != E_CAMERA_GROUP_NONE)
    {
        uVar1 = (eChGroup - E_CAMERA_GROUP_ID0) & 0xff;
        g_stCommonIspSysInfo.tSync3aInto[uVar1].u8SyncNum = g_stCommonIspSysInfo.tSync3aInto[uVar1].u8SyncNum + 1;
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
        {
            CamOsPrintf("%s Group=%d Sync3aType=0x%X\n","COMMON_ISP_Sync3aInit",pIspChData->eSync3aGroupId ,pIspChData->eSync3aType);
            return;
        }
    }
}

void COMMON_ISP_Sync3aDeInit(CommonIspChData_t *pIspChData)
{
    u32 uVar1;

    if (pIspChData->eSync3aGroupId != E_CAMERA_GROUP_NONE)
    {
        uVar1 = (pIspChData->eSync3aGroupId - E_CAMERA_GROUP_ID0) & 0xff;
        g_stCommonIspSysInfo.tSync3aInto[uVar1].u8SyncNum = g_stCommonIspSysInfo.tSync3aInto[uVar1].u8SyncNum + 0xff;
    }
}

MS_BOOL COMMON_ISP_IsSync3aStatsReady(CommonIspSync3aInfo_t *pSync3aInfo)
{
    MS_BOOL *pMVar1;

    MS_BOOL(*paMVar2) [4];
    u8 uVar3;
    uVar3 = 0;
    paMVar2 = pSync3aInfo->bStatsBufReady;
    do
    {
        pMVar1 = *paMVar2;
        if ((*paMVar2)[0] == 1)
            uVar3 = uVar3 + 1;
        paMVar2 = (MS_BOOL (*) [4])(pMVar1 + 1);
    } while ((MS_BOOL (*) [4])(pMVar1 + 1) != (MS_BOOL (*) [4])((u8 *)pSync3aInfo + 0x5));
    return pSync3aInfo->u8SyncNum == uVar3;
}

int COMMON_ISP_Do3AStatsPostProcessing(CommonIspSync3aInfo_t *pSync3aInfo, CameraAeStatsPostProcessing_e eAeStatsType, CameraAwbStatsPostProcessing_e eAwbStatsType)
{
    char *p0;
    int iVar1;
    u32 uVar3;
    int iVar4;
    int iVar5;
    u16 **ppuVar6;
    CommonIspChData_t *pCVar7;
    u16 *puVar8;
    void *pvVar9;
    int iVar10;
    u32 b;
    u8 *puVar11;
    void *pvVar12;
    u16 *puVar13;
    void *pvVar14;
    void *pvVar15;
    u8 *puVar16;
    void *pvVar17;
    u16 **ppuVar18;
    u8 *puVar19;
    u64 uVar20;
    u8 *pAE0[4];
    u8 *pAWB[4];
    u16 *pHisto0[4];
    u8 *pAWB_short_frame[4];
    u16 *pHisto0_short_frame[4];

    iVar5 = 0;
    b = (u32)pSync3aInfo->u8SyncNum;
    iVar1 = 1;
    uVar3 = 0;
    do
    {
        if (*(s8 *)((int)(pSync3aInfo->bStatsBufReady + -1) + 3 + iVar1) == 1)
        {
            pCVar7 = g_stCommonIspDev[0]._pIspChDatas[iVar1 + -1];
            if ((pCVar7 == NULL) || (pCVar7->_bIspChnEn == 0))
            {
                uVar3 = IspLogGetEn();
                if (-1 < (int)(uVar3 << 0x1e))
                    return -1;
                CamOsPrintf("%s Ch[%d][%d] was not esist\n");
                return -1;
            }
            puVar16 = pCVar7->_pstIspAllStatsRefBuf.pAE0;
            puVar11 = pCVar7->_pstIspAllStatsRefBuf.pAWB;
            puVar13 = pCVar7->_pstIspAllStatsRefBuf.pHisto0;
            puVar19 = pCVar7->_pstIspAllStatsRefBuf.pAWB_short_frame;
            puVar8 = pCVar7->_pstIspAllStatsRefBuf.pHisto0_Short_Frame;
            pAE0[uVar3] = puVar16;
            pAWB[uVar3] = puVar11;
            pHisto0[uVar3] = puVar13;
            pAWB_short_frame[uVar3] = puVar19;
            pHisto0_short_frame[uVar3] = puVar8;
            if ((((puVar16 == NULL) || (puVar13 == NULL)) || (puVar11 == NULL)) || (puVar19 == NULL))
            {
                iVar5 = -5;
            }
            else if (puVar8 == NULL)
                iVar5 = -5;
            uVar3 = uVar3 + 1;
        }
        iVar1 = iVar1 + 1;
    } while (iVar1 != 5);
    pvVar17 = pSync3aInfo->tStatsRefBuf.pAE0;
    pvVar12 = pSync3aInfo->tStatsRefBuf.pAWB;
    pvVar14 = pSync3aInfo->tStatsRefBuf.pHisto0;
    pvVar9 = pSync3aInfo->tStatsRefBuf.pAWB_short_frame;
    pvVar15 = pSync3aInfo->tStatsRefBuf.pHisto0_Short_Frame;
    if (((pvVar17 == NULL) || (pvVar14 == NULL)) || ((pvVar12 == NULL || (pvVar9 == NULL))))
    {
        iVar5 = -4;
    }
    else if (pvVar15 == NULL)
        iVar5 = -4;
    if (uVar3 != b)
        iVar5 = -3;
    if (uVar3 == 0)
    {
        if (b != 0)
        {
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1f))
                return -1;
            p0 = "[%s] StatsBufReady is not ready\n";
            goto LAB_600312b8;
        }
    LAB_600312ac:
        uVar3 = IspLogGetEn();
        if (-1 < (int)(uVar3 << 0x1f))
            return -1;
        p0 = "[%s] ChSyncNum is 0\n";
        goto LAB_600312b8;
    }
    if (b == 0)
        goto LAB_600312ac;
    if (iVar5 == 0)
    {
        if (eAeStatsType == E_CAMERA_AE_STATS_PP_TYPE_MERGE_AVG)
        {
            iVar1 = 0;
            do
            {
                uVar3 = 0;
                iVar5 = 0;
                do
                {
                    uVar3 = uVar3 + pAE0[iVar5][iVar1];
                    iVar5 = iVar5 + 1;
                } while (iVar5 < (int)b);
                uVar3 = ((u32)(uVar3) / (u32)(b));
                *(s8 *)((int)pvVar17 + iVar1) = (s8)uVar3;
                iVar1 = iVar1 + 1;
            } while (iVar1 != 0xb400);
            iVar1 = 0;
            do
            {
                iVar4 = 0;
                iVar5 = iVar4;
                iVar10 = iVar4;
                ppuVar6 = pHisto0_short_frame;
                ppuVar18 = pHisto0;
                do
                {
                    iVar5 = iVar5 + 1;
                    iVar4 = iVar4 + (u32)*(u16 *)((int)*ppuVar18 + iVar1);
                    iVar10 = iVar10 + (u32)*(u16 *)((int)*ppuVar6 + iVar1);
                    ppuVar6 = ppuVar6 + 1;
                    ppuVar18 = ppuVar18 + 1;
                } while (iVar5 < (int)b);
                *(short *)((int)pvVar14 + iVar1) = (short)iVar4;
                *(short *)((int)pvVar15 + iVar1) = (short)iVar10;
                iVar1 = iVar1 + 2;
            } while (iVar1 != 0x100);
        }
        if (eAwbStatsType == E_CAMERA_AWB_STATS_PP_TYPE_MERGE_LINE_INTERLEAVE)
        {
            iVar1 = 0;
            do
            {
                uVar20 = (((u64)(u32)((int)(iVar1) % (int)(b)) << 32) | (u32)((int)(iVar1) / (int)(b)));
                iVar5 = (int)(uVar20 >> 0x20);
                iVar10 = iVar1 * 0x180;
                iVar1 = iVar1 + 1;
                CamOsMemcpy((void *)((int)pvVar12 + iVar10),pAWB[iVar5] + iVar10,0x180);
                CamOsMemcpy((void *)((int)pvVar9 + iVar10),pAWB_short_frame[iVar5] + iVar10,0x180);
            } while (iVar1 != 0x5a);
        }
        return 0;
    }
    switch (iVar5)
    {
        case -5:
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1f))
                return -1;
            p0 = "[%s] Source Data is NULL pointer\n";
            break;
        case -4:
            uVar3 = IspLogGetEn();
            if (-1 < (int)(uVar3 << 0x1f))
                return -1;
            p0 = "[%s] Result Data is NULL pointer\n";
            break;
        case -3:
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("[%s] StatsBufReady count and ChSyncNum is mismatched (%d, %d)\n", "COMMON_ISP_Do3AStatsPostProcessing",-3,b);
        default:
            goto LAB_600313c2;
    }
LAB_600312b8:
    CamOsPrintf(p0,"COMMON_ISP_Do3AStatsPostProcessing");
LAB_600313c2:
    return -1;
}

MS_BOOL COMMON_ISP_Sync3aStatsFrameDoneProc(CommonIspChData_t *pIspChData)
{
    MS_BOOL MVar1;
    CommonIspChData_t *pCVar2;
    CommonIspChData_t **ppCVar3;
    CameraAwbStatsPostProcessing_e eAwbStatsType;
    int iVar4;
    CameraChGroup_e eSync3aGroup;
    u32 uVar5;
    CommonIspChData_t **ppCVar6;
    CameraAeStatsPostProcessing_e eAeStatsType;

    eSync3aGroup = pIspChData->eSync3aGroupId;
    MVar1 = COMMON_ISP_IsSync3aMode(eSync3aGroup);
    if (MVar1 != 0)
    {
        uVar5 = (eSync3aGroup - E_CAMERA_GROUP_ID0) & 0xff;
        g_stCommonIspSysInfo.tSync3aInto[uVar5].bStatsBufReady[pIspChData->_uIspDevId] [pIspChData->_uIspChnId] = 1;
        MVar1 = COMMON_ISP_IsSync3aStatsReady(g_stCommonIspSysInfo.tSync3aInto + uVar5);
        if (MVar1 == 1)
        {
            ppCVar6 = g_stCommonIspDev[0]._pIspChDatas;
            iVar4 = 0;
            ppCVar3 = g_stCommonIspDev[0]._pIspChDatas;
            do
            {
                pCVar2 = *ppCVar3;
                MVar1 = COMMON_ISP_IsSameSync3aGroup(eSync3aGroup,pCVar2);
                if (MVar1 == 1)
                    goto LAB_60031472;
                iVar4 = iVar4 + 1;
                ppCVar3 = ppCVar3 + 1;
            } while (iVar4 != 4);
            pCVar2 = NULL;
        LAB_60031472:
            CamOsMemcpy(&g_stCommonIspSysInfo.tSync3aInto[uVar5].tStatsRefBuf, &pCVar2->_pstIspAllStatsRefBuf,0x2c);
            if ((int)(pIspChData->eSync3aType << 0x1f) < 0)
            {
                eAeStatsType = pIspChData->eAeStatsPostProcessing;
            }
            else
                eAeStatsType = E_CAMERA_AE_STATS_PP_TYPE_SEP;
            if ((int)(pIspChData->eSync3aType << 0x1e) < 0)
            {
                eAwbStatsType = pIspChData->eAwbStatsPostProcessing;
            }
            else
                eAwbStatsType = E_CAMERA_AWB_STATS_PP_TYPE_SEP;
            iVar4 = COMMON_ISP_Do3AStatsPostProcessing(g_stCommonIspSysInfo.tSync3aInto + uVar5,eAeStatsType,eAwbStatsType);
            if (iVar4 == 0)
            {
                do
                {
                    ppCVar3 = ppCVar6 + 1;
                    pCVar2 = *ppCVar6;
                    MVar1 = COMMON_ISP_IsSameSync3aGroup(pIspChData->eSync3aGroupId,pCVar2);
                    if (MVar1 != 0)
                    {
                        if (eAeStatsType != E_CAMERA_AE_STATS_PP_TYPE_SEP)
                        {
                            pCVar2->_pstIspAllStatsRefBuf.pAE0 = g_stCommonIspSysInfo.tSync3aInto[uVar5].tStatsRefBuf.pAE0;
                            pCVar2->_pstIspAllStatsRefBuf.pAE1 = g_stCommonIspSysInfo.tSync3aInto[uVar5].tStatsRefBuf.pAE1;
                            pCVar2->_pstIspAllStatsRefBuf.pHisto0 = g_stCommonIspSysInfo.tSync3aInto[uVar5].tStatsRefBuf.pHisto0;
                            pCVar2->_pstIspAllStatsRefBuf.pHisto0_Short_Frame = g_stCommonIspSysInfo.tSync3aInto[uVar5].tStatsRefBuf.pHisto0_Short_Frame;
                        }
                        if (eAwbStatsType != E_CAMERA_AWB_STATS_PP_TYPE_SEP)
                        {
                            pCVar2->_pstIspAllStatsRefBuf.pAWB = g_stCommonIspSysInfo.tSync3aInto[uVar5].tStatsRefBuf.pAWB;
                            pCVar2->_pstIspAllStatsRefBuf.pAWB_short_frame = g_stCommonIspSysInfo.tSync3aInto[uVar5].tStatsRefBuf.pAWB_short_frame;
                        }
                    }
                    ppCVar6 = ppCVar3;
                } while (ppCVar3 != (CommonIspChData_t **)g_stCommonIspDev[0]._uIspCtrlFlags);
            }
            CamOsMemset(g_stCommonIspSysInfo.tSync3aInto[uVar5].bStatsBufReady,0,4);
            return 1;
        }
    }
    return 0;
}

void COMMON_ISP_Sync3aWdrFrameDoneProc(CommonIspChData_t *pIspChData, CommonIspProcFrameInfo_t *pIspProcFrameInfo)
{
    u8 bVar1;
    MS_BOOL MVar2;
    void *pvVar3;
    u32 uVar4;
    s32 (*p_Var5)(void *, u32);
    u32 uVar6;
    CameraChGroup_e CVar7;
    u32 uVar8;
    CommonIspChData_t *pIspChData_00;
    int iVar9;
    CommonIspChData_t **ppCVar10;
    u32 uVar11;

    CVar7 = pIspChData->eSync3aGroupId;
    MVar2 = COMMON_ISP_IsSync3aMode(CVar7);
    if (MVar2 != 0)
    {
        MVar2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        uVar8 = (CVar7 - E_CAMERA_GROUP_ID0) & 0xff;
        if (MVar2 == 0)
        {
            uVar6 = 0;
            uVar11 = 0;
        }
        else
        {
            if (pIspChData->_bIspInject3aProc == 1)
            {
                uVar6 = (u32)pIspProcFrameInfo->uProcFrmFrameId;
            }
            else
                uVar6 = (u32)pIspChData->_u64IspFrameCount;
            uVar6 = uVar6 & 7;
            uVar11 = (u32)g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].nTotalFrameNum;
        }
        pvVar3 = BufGetVirtAddr(pIspProcFrameInfo->hWdr0Buf);
        g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].stWdrBuf[uVar11].pWdr0Buf = pvVar3;
        pvVar3 = BufGetVirtAddr(pIspProcFrameInfo->hWdr1Buf);
        g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].stWdrBuf[uVar11].pWdr1Buf = pvVar3;
        g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].pWdrHnd[uVar11] = pIspProcFrameInfo->hWdr0Buf;
        g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].nTotalFrameNum = g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].nTotalFrameNum + 1;
        p_Var5 = g_stCommonIspDev[pIspChData->_uIspDevId]._stIspMemAlloc.flush_cache;
        pvVar3 = BufGetVirtAddr(pIspProcFrameInfo->hWdr0Buf);
        uVar4 = DRV_ISP_WdrGetBigBufSize();
        (*p_Var5)(pvVar3,uVar4);
        p_Var5 = g_stCommonIspDev[pIspChData->_uIspDevId]._stIspMemAlloc.flush_cache;
        pvVar3 = BufGetVirtAddr(pIspProcFrameInfo->hWdr1Buf);
        uVar4 = DRV_ISP_WdrGetSmallBufSize();
        (*p_Var5)(pvVar3,uVar4);
        bVar1 = g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].nTotalFrameNum;
        if (g_stCommonIspSysInfo.tSync3aInto[uVar8].u8SyncNum <= bVar1)
        {
            iVar9 = 0;
            CVar7 = pIspChData->eSync3aGroupId;
            ppCVar10 = g_stCommonIspDev[0]._pIspChDatas;
            do
            {
                pIspChData_00 = *ppCVar10;
                MVar2 = COMMON_ISP_IsSameSync3aGroup(CVar7,pIspChData_00);
                if (MVar2 == 1)
                    goto LAB_00043a14;
                iVar9 = iVar9 + 1;
                ppCVar10 = ppCVar10 + 1;
            } while (iVar9 != 4);
            pIspChData_00 = NULL;
        LAB_00043a14:
            g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].nFrameCntHori = bVar1;
            g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].nFrameCntVert = 1;
            if ((-1 < (int)((u32)*(u16 *)((char *)&g_nIspDbgSkipFuncFlag + 2) << 0x1f)) && (pIspChData_00 != NULL))
                CameraIspAlgo_DoWdrStitchingLpf(pIspChData_00->tIq[pIspChData_00->_uIspIqActIndex].hIq, g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo + uVar6);
            g_stCommonIspSysInfo.tSync3aInto[uVar8].tWdrInfo[uVar6].nTotalFrameNum = 0;
        }
    }
}

int COMMON_ISP_CmdqAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    BufPoolHandle pvVar4;
    MI_U32 MVar5;
    MS_U32 nReqSize;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    void *pVirtAddr;
    ss_phys_addr_t nPhysAddr;
    ss_miu_addr_t nMiuAddr;
    char strName[10];

    nPhysAddr = 0;
    nMiuAddr = 0;
    MVar5 = pstCommonIspChnRes->u32MhalDevId;
    pVirtAddr = NULL;
    strncpy(strName,"ISP0_CMDQ",10);
    if ((g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.nMiuAddr == 0) && (g_stCommonIspDev[MVar5].hIspCmdqBufPoolHnd == (BufPoolHandle)0x0))
    {
        ptMemAlloc = NULL;
        if ((pstCommonIspChnRes->stMhalIspAlloc.alloc != NULL) && (pstCommonIspChnRes->stMhalIspAlloc.free != NULL))
            ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
        uVar1 = HalIspGetCmdqBuffSizePerFrame();
        nReqSize = uVar1 << 1;
        g_stCommonIspDev[MVar5].u32IspCmdqBufPoolUnitSize = uVar1;
        if (nReqSize != 0)
        {
            iVar2 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,nReqSize,&nPhysAddr,&pVirtAddr, &nMiuAddr,1);
            if (iVar2 == -1)
            {
                COMMON_ISP_CmdqReleaseBuffer(pIspChData);
                uVar3 = IspLogGetEn();
                if (-1 < (int)(uVar3 << 0x1e))
                    return -1;
                CamOsPrintf("Failed to allocate Cmdq-Buffer physical memory, req size = 0x%X\n",nReqSize);
                return -1;
            }
            CamOsMemset(pVirtAddr,0,nReqSize);
            g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.nMiuAddr = nMiuAddr;
            g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.nWidth = u32InWidth;
            g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.nHeight = u32InHeight;
            g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.pVirt = pVirtAddr;
            *(u32 *)&g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.nPhysAddr = (u32)nPhysAddr ;
            *(u32 *)((int)&g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.nPhysAddr + 4) = *(u32 *)((char *)&nPhysAddr + 4);
            g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.nBufSize = nReqSize;
            g_stCommonIspDev[MVar5].stIspCmdqBufPoolInfo.nPitch = 0;
            pvVar4 = BufPoolInit(2,g_stCommonIspDev[MVar5].u32IspCmdqBufPoolUnitSize, nPhysAddr,pVirtAddr, nMiuAddr);
            g_stCommonIspDev[MVar5].hIspCmdqBufPoolHnd = pvVar4;
            if (pvVar4 == (BufPoolHandle)0x0)
            {
                COMMON_ISP_CmdqReleaseBuffer(pIspChData);
                return -1;
            }
        }
    }
    return 0;
}

int COMMON_ISP_RotAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    MS_BOOL MVar1;
    u8 bVar2;
    u32 uVar3;
    u32 nReqSize;
    int iVar4;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    void *pVirtAddr;
    ss_phys_addr_t nPhysAddr;
    ss_miu_addr_t nMiuAddr;
    IspRotParam_t stRotParam;
    char strName[10];

    nPhysAddr = 0;
    nMiuAddr = 0;
    pVirtAddr = NULL;
    strncpy(strName,"ISP0_TURN",10);
    memset(&stRotParam,0,0x58);
    if (pIspChData->stIspRotBufPoolInfo.nMiuAddr == 0)
    {
        ptMemAlloc = NULL;
        if ((pstCommonIspChnRes->stMhalIspAlloc.alloc != NULL) && (ptMemAlloc = NULL, pstCommonIspChnRes->stMhalIspAlloc.free != NULL))
            ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
        MVar1 = HalIspIsModuleAfterRot(E_ISP_MODULE_ROT);
        if (MVar1 == 0)
        {
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("[%s] rot=%d\n","COMMON_ISP_RotAllocateBuffer", pstCommonIspChnRes->stMhalIspRotCfg.enRotType);
            MVar1 = HalIspIsRotEngineType(pstCommonIspChnRes->stMhalIspRotCfg.enRotType);
            if ((MVar1 != 0) && (pIspChData->stIspRotBufPoolInfo.nMiuAddr == 0))
            {
                CamOsMemset(&stRotParam,0,0x58);
                stRotParam.eRotType = pstCommonIspChnRes->stMhalIspRotCfg.enRotType;
                stRotParam.u16FrameWidth = (u16)u32InWidth;
                stRotParam.u16FrameHeight = (u16)u32InHeight;
                stRotParam.u16ExtraEn = (u16)pstCommonIspChnRes->stMhalIspRotCfg.u32ExtraEn;
                stRotParam.u16SliceRatio = 0x4b0;
                stRotParam.u16ClockRatioBeta = 1000;
                MVar1 = COMMON_ISP_IsFrameMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
                if (MVar1 == 0)
                {
                    stRotParam.u32RotAction = stRotParam.u32RotAction & 0xfffffffd;
                    stRotParam.u16Fps = (u16)pIspChData->_u32IspSnrFpsInfo;
                }
                else
                {
                    stRotParam.u32RotAction = stRotParam.u32RotAction | 2;
                    stRotParam.u16Fps = (u16)pstCommonIspChnRes->stMhalIspRotCfg.u32MaxFps;
                }
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1f) < 0)
                    CamOsPrintf("[%s] W=%d, H=%d, fps=%d, E=%d, RotAction=0x%X\n", "COMMON_ISP_RotAllocateBuffer",(u32)stRotParam.u16FrameWidth, (u32)stRotParam.u16FrameHeight,(u32)stRotParam.u16Fps, (u32)stRotParam.u16ExtraEn,stRotParam.u32RotAction);
                bVar2 = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
                nReqSize = DRV_ISP_RotCalBufSize(&stRotParam,(u16)bVar2,1);
                if (nReqSize != 0)
                {
                    iVar4 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,nReqSize,&nPhysAddr, &pVirtAddr,&nMiuAddr,0);
                    if (iVar4 == -1)
                    {
                        uVar3 = IspLogGetEn();
                        if ((int)(uVar3 << 0x1e) < 0)
                            CamOsPrintf("Failed to allocate TURN physical memory, req size = 0x%X\n",nReqSize);
                        COMMON_ISP_3dnrReleaseBuffer(pIspChData,0,1);
                        return -1;
                    }
                    CamOsMemset(pVirtAddr,0,nReqSize);
                    pIspChData->stIspRotBufPoolInfo.nBufSize = nReqSize;
                    pIspChData->stIspRotBufPoolInfo.nWidth = u32InWidth;
                    pIspChData->stIspRotBufPoolInfo.nHeight = u32InHeight;
                    pIspChData->stIspRotBufPoolInfo.pVirt = pVirtAddr;
                    pIspChData->stIspRotBufPoolInfo.nPitch = u32InWidth;
                    pIspChData->stIspRotBufPoolInfo.nPhysAddr = nPhysAddr;
                    pIspChData->stIspRotBufPoolInfo.nMiuAddr = nMiuAddr;
                    stRotParam.u32RotBaseAddr = nMiuAddr;
                }
                CamOsMemcpy(&pIspChData->_stIspRotCfgParam,&stRotParam,0x58);
            }
        }
    }
    return 0;
}

void COMMON_ISP_3dnrGetConfigByLevel(MS_U32 n3DnrLevel, MS_U32 *pnDnrEngineToEnableNum, Isp3dnrCompressLevel_e *ptDnrEngineCompressLevel)
{
    Isp3dnrCompressLevel_e IVar1;

    switch (n3DnrLevel)
    {
        case 1:
            *pnDnrEngineToEnableNum = 1;
            IVar1 = eIsp3DNRCompressLevel_6;
            break;
        case 2:
            *pnDnrEngineToEnableNum = 1;
            IVar1 = eIsp3DNRCompressLevel_5;
            break;
        case 3:
            *pnDnrEngineToEnableNum = 1;
            IVar1 = eIsp3DNRCompressLevel_3;
            break;
        case 4:
            *pnDnrEngineToEnableNum = 1;
            IVar1 = eIsp3DNRCompressLevel_2;
            break;
        case 5:
            *pnDnrEngineToEnableNum = 1;
            *ptDnrEngineCompressLevel = eIsp3DNRCompressLevel_1;
            goto LAB_60032482;
        case 6:
            *pnDnrEngineToEnableNum = 1;
            IVar1 = eIsp3DNRCompressLevel_7;
            break;
        default:
            *pnDnrEngineToEnableNum = 0;
            *ptDnrEngineCompressLevel = eIsp3DNRCompressLevel_0;
            goto LAB_60032482;
    }
    *ptDnrEngineCompressLevel = IVar1;
LAB_60032482:
    ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
    if (1 < *pnDnrEngineToEnableNum)
        *pnDnrEngineToEnableNum = 1;
}

int COMMON_ISP_3dnrAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    u64 v1;
    MS_BOOL MVar1;
    u32 uVar2;
    u32 uVar3;
    int iVar4;
    char *p0;
    u32 v3;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    u32 uVar5;
    MS_U32 v2;
    int iVar6;
    void *pVirtAddr;
    MS_U32 u32DnrEngineToEnableNum;
    ss_phys_addr_t nPhysAddr;
    ss_miu_addr_t nMiuAddr;
    Isp3dnrCompressLevel_e tDnrCompressLevel[2];
    char strName[16];

    pVirtAddr = NULL;
    u32DnrEngineToEnableNum = 0;
    tDnrCompressLevel[0] = eIsp3DNRCompressLevel_0;
    tDnrCompressLevel[1] = eIsp3DNRCompressLevel_0;
    nPhysAddr = 0;
    nMiuAddr = 0;
    if ((pstCommonIspChnRes->stMhalIspAlloc.alloc == NULL) || (pstCommonIspChnRes->stMhalIspAlloc.free == NULL))
    {
        ptMemAlloc = NULL;
    }
    else
        ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
    MVar1 = HalIspIsModuleAfterRot(E_ISP_MODULE_3DNR);
    v2 = u32InWidth;
    if (((MVar1 != 0) && (MVar1 = COMMON_ISP_IsRotMode(pstCommonIspChnRes->stMhalIspRotCfg.enRotType), MVar1 != 0) ) && (-1 < (int)(u32AllocFailStatus << 0x1d)))
    {
        v2 = u32InHeight;
        u32InHeight = u32InWidth;
    }
    COMMON_ISP_3dnrGetConfigByLevel(pstCommonIspChnRes->stMhalIspInputCfg.u323DNRLevel,&u32DnrEngineToEnableNum, tDnrCompressLevel);
    if (u32DnrEngineToEnableNum == 0)
        return -1;
    pIspChData->_stIspDnrCfgAttr.u16InWidth = (u16)v2;
    pIspChData->_stIspDnrCfgAttr.eCompressLevel = tDnrCompressLevel[0];
    pIspChData->_stIspDnrCfgAttr.u16InHeight = (u16)u32InHeight;
    pIspChData->_stIspDnrCfgAttr.ePreHistDS = E_ISP_DNR_PREHIST_DS_1_8;
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1f) < 0)
        CamOsPrintf("[%s] level=%d, w=%d, h=%d\n","COMMON_ISP_3dnrAllocateBuffer", pstCommonIspChnRes->stMhalIspInputCfg.u323DNRLevel,v2,u32InHeight);
    if ((pIspChData->stIsp3dnrHistBufPoolInfo.nMiuAddr == 0) && (uVar3 = DRV_ISP_3dnrGetHistBufSize(&pIspChData->_stIspDnrCfgAttr), uVar3 != 0))
    {
        iVar4 = CamOsStrlen("DNR0_INFO1");
        CamOsStrncpy(strName,"DNR0_INFO1",iVar4 + 1);
        iVar4 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,uVar3,&nPhysAddr,&pVirtAddr, &nMiuAddr,0);
        if (iVar4 != -1)
        {
            CamOsMemset(pVirtAddr,0,4);
            pIspChData->stIsp3dnrHistBufPoolInfo.nWidth = v2;
            pIspChData->stIsp3dnrHistBufPoolInfo.nHeight = u32InHeight;
            pIspChData->stIsp3dnrHistBufPoolInfo.pVirt = pVirtAddr;
            pIspChData->stIsp3dnrHistBufPoolInfo.nBufSize = uVar3;
            pIspChData->stIsp3dnrHistBufPoolInfo.nPitch = v2;
            pIspChData->stIsp3dnrHistBufPoolInfo.nPhysAddr = nPhysAddr;
            pIspChData->stIsp3dnrHistBufPoolInfo.nMiuAddr = nMiuAddr;
            pIspChData->_stIspDnrCfgAttr.u32HistBaseAddr = nMiuAddr;
            goto LAB_60032612;
        }
        COMMON_ISP_3dnrReleaseBuffer(pIspChData,1,0);
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return -1;
        p0 = "[%s] Fail to allocate HIST buffer!!!!!\n";
    LAB_600325da:
        iVar4 = -1;
        CamOsPrintf(p0,"COMMON_ISP_3dnrAllocateBuffer");
    }
    else
    {
    LAB_60032612:
        if ((pIspChData->stIsp3dnrRefBufPoolInfo.nMiuAddr == 0) && (uVar3 = DRV_ISP_3dnrGetRefBufSize(&pIspChData->_stIspDnrCfgAttr), uVar3 != 0))
        {
            iVar4 = CamOsStrlen("DNR0_INFO0");
            CamOsStrncpy(strName,"DNR0_INFO0",iVar4 + 1);
            iVar4 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,uVar3,&nPhysAddr,&pVirtAddr, &nMiuAddr,0);
            if (iVar4 == -1)
            {
                COMMON_ISP_3dnrReleaseBuffer(pIspChData,1,0);
                uVar2 = IspLogGetEn();
                if (-1 < (int)(uVar2 << 0x1e))
                    return -1;
                p0 = "[%s] Fail to allocate REF buffer!!!!!\n";
                goto LAB_600325da;
            }
            CamOsMemset(pVirtAddr,0,4);
            pIspChData->stIsp3dnrRefBufPoolInfo.nWidth = v2;
            pIspChData->stIsp3dnrRefBufPoolInfo.nHeight = u32InHeight;
            pIspChData->stIsp3dnrRefBufPoolInfo.pVirt = pVirtAddr;
            pIspChData->stIsp3dnrRefBufPoolInfo.nBufSize = uVar3;
            pIspChData->stIsp3dnrRefBufPoolInfo.nPitch = v2;
            pIspChData->stIsp3dnrRefBufPoolInfo.nPhysAddr = nPhysAddr;
            pIspChData->stIsp3dnrRefBufPoolInfo.nMiuAddr = nMiuAddr;
            *(u32 *)pIspChData->_stIspDnrCfgAttr.u32RefBaseRdmaAddr = (u32)nMiuAddr;
            *(int *)((int)pIspChData->_stIspDnrCfgAttr.u32RefBaseRdmaAddr + 4) = *(u32 *)((char *)&nMiuAddr + 4);
            *(u32 *)pIspChData->_stIspDnrCfgAttr.u32RefBaseWdmaAddr = (u32)nMiuAddr;
            *(int *)((int)pIspChData->_stIspDnrCfgAttr.u32RefBaseWdmaAddr + 4) = *(u32 *)((char *)&nMiuAddr + 4);
        }
        if (pIspChData->stIsp3dnrMotBufPoolInfo.nMiuAddr == 0)
        {
            uVar3 = DRV_ISP_TnrGetBufSize(&pIspChData->_stIspDnrCfgAttr);
            CamOsPrintf(">>>>>>>>wh %dx%d, size %d \n",(u32)pIspChData->_stIspDnrCfgAttr.u16InWidth, (u32)pIspChData->_stIspDnrCfgAttr.u16InHeight,uVar3);
            MVar1 = COMMON_ISP_IsFrameMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
            if ((MVar1 != 0) && (MVar1 = HalIspTnrIsEnablePingPong(pstCommonIspChnRes->stMhalIspInputCfg.u323DNRLevel), MVar1 != 0))
                uVar3 = uVar3 << 1;
            if (uVar3 != 0)
            {
                iVar4 = CamOsStrlen("DNR0_INFO2");
                CamOsStrncpy(strName,"DNR0_INFO2",iVar4 + 1);
                iVar4 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,uVar3,&nPhysAddr,&pVirtAddr, &nMiuAddr,0);
                if (iVar4 == -1)
                {
                    COMMON_ISP_3dnrReleaseBuffer(pIspChData,1,0);
                    uVar2 = IspLogGetEn();
                    if (-1 < (int)(uVar2 << 0x1e))
                        return -1;
                    p0 = "[%s] Fail to allocate MOT buffer!!!!!\n";
                    goto LAB_600325da;
                }
                CamOsMemset(pVirtAddr,0,uVar3);
                pIspChData->stIsp3dnrMotBufPoolInfo.nBufSize = uVar3;
                pIspChData->stIsp3dnrMotBufPoolInfo.nWidth = v2;
                pIspChData->stIsp3dnrMotBufPoolInfo.nHeight = u32InHeight;
                pIspChData->stIsp3dnrMotBufPoolInfo.pVirt = pVirtAddr;
                pIspChData->stIsp3dnrMotBufPoolInfo.nPitch = v2;
                *(u32 *)&pIspChData->stIsp3dnrMotBufPoolInfo.nPhysAddr = (u32)nPhysAddr;
                *(u32 *)((int)&pIspChData->stIsp3dnrMotBufPoolInfo.nPhysAddr + 4) = *(u32 *)((char *)&nPhysAddr + 4) ;
                pIspChData->stIsp3dnrMotBufPoolInfo.nMiuAddr = nMiuAddr;
                MVar1 = COMMON_ISP_IsFrameMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
                if ((MVar1 != 0) && (MVar1 = HalIspTnrIsEnablePingPong(pstCommonIspChnRes->stMhalIspInputCfg.u323DNRLevel), MVar1 != 0))
                {
                    uVar2 = IspLogGetEn();
                    uVar5 = uVar3 >> 1;
                    if ((int)(uVar2 << 0x1f) < 0)
                    {
                        v1 = nMiuAddr;
                        iVar4 = (u32)nMiuAddr + uVar5;
                        iVar6 = *(u32 *)((char *)&nMiuAddr + 4) + (u32)((u32)((u32)nMiuAddr) + (u32)(uVar5) < (u32)((u32)nMiuAddr));
                        v3 = DRV_ISP_TnrGetBufSize(&pIspChData->_stIspDnrCfgAttr);
                        CamOsPrintf("[%s] TNR PingPong Addr=(0x%llx,0x%llx), Size=(%d,%d)\n", "COMMON_ISP_3dnrAllocateBuffer",v1,(((u64)(u32)(iVar6) << 32) | (u32)(iVar4)),v3,uVar3);
                    }
                    pIspChData->stIsp3dnrMotBufPoolInfo.nBufSize = uVar5;
                }
                *(u32 *)pIspChData->_stIspMotCfgAttr.u32MotBaseRdmaAddr = (u32)nMiuAddr;
                *(int *)((int)pIspChData->_stIspMotCfgAttr.u32MotBaseRdmaAddr + 4) = *(u32 *)((char *)&nMiuAddr + 4);
                *(u32 *)pIspChData->_stIspMotCfgAttr.u32MotBaseWdmaAddr = (u32)nMiuAddr;
                *(int *)((int)pIspChData->_stIspMotCfgAttr.u32MotBaseWdmaAddr + 4) = *(u32 *)((char *)&nMiuAddr + 4);
            }
        }
        iVar4 = 0;
    }
    return iVar4;
}

int COMMON_ISP_StatsAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    ss_phys_addr_t PhysBase;
    void *pVirtBase;
    u32 uVar1;
    u32 uVar2;
    MS_BOOL MVar3;
    int iVar4;
    BufPoolHandle pvVar5;
    u32 uVar6;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    u32 uVar7;
    MS_U32 MVar8;
    void *pVirtAddr;
    ss_phys_addr_t nPhysAddr;
    ss_miu_addr_t nMiuAddr;
    char strName[11];

    nPhysAddr = 0;
    nMiuAddr = 0;
    pVirtAddr = NULL;
    strncpy(strName,"ISP0_STATS",0xb);
    if (pIspChData->stIspStatsBufPoolInfo.nMiuAddr == 0)
    {
        if ((pstCommonIspChnRes->stMhalIspAlloc.alloc == NULL) || (pstCommonIspChnRes->stMhalIspAlloc.free == NULL))
        {
            ptMemAlloc = NULL;
        }
        else
            ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
        MVar3 = HalIspIsModuleAfterRot(E_ISP_MODULE_STATS);
        MVar8 = u32InWidth;
        if (((MVar3 != 0) && (MVar3 = COMMON_ISP_IsRotMode(pstCommonIspChnRes->stMhalIspRotCfg.enRotType), MVar3 != 0)) && (-1 < (int)(u32AllocFailStatus << 0x1d)))
        {
            MVar8 = u32InHeight;
            u32InHeight = u32InWidth;
        }
        iVar4 = DRV_ISP_GetHwStatisticsBufferSize();
        uVar6 = iVar4 + 0xf;
        if ((int)uVar6 < 0)
            uVar6 = iVar4 + 0x1e;
        if ((uVar6 & 0xfffffff0) != 0)
        {
            MVar3 = COMMON_ISP_IsFrameMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
            if (MVar3 == 0)
            {
                uVar7 = ((int)uVar6 >> 4) << 5;
                uVar6 = 2;
            }
            else
            {
                uVar7 = ((int)uVar6 >> 4) << 7;
                uVar6 = 8;
            }
            iVar4 = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId,ptMemAlloc,strName,uVar7,&nPhysAddr,&pVirtAddr, &nMiuAddr,ptMemAlloc != NULL);
            if (iVar4 == -1)
            {
                COMMON_ISP_StatsReleaseBuffer(pIspChData);
                uVar6 = IspLogGetEn();
                if (-1 < (int)(uVar6 << 0x1e))
                    return -1;
                CamOsPrintf("Failed to allocate Stats physical memory, req size = 0x%X\n",uVar7);
                return -1;
            }
            if ((int)(g_nIspDbgSkipFuncFlag << 10) < 0)
                CamOsMemset(pVirtAddr,0,uVar7);
            uVar2 = *(u32 *)((char *)&nMiuAddr + 4);
            uVar1 = (u32)nMiuAddr;
            pVirtBase = pVirtAddr;
            PhysBase = nPhysAddr;
            pIspChData->stIspStatsBufPoolInfo.nBufSize = uVar7;
            pIspChData->stIspStatsBufPoolInfo.pVirt = pVirtAddr;
            pIspChData->stIspStatsBufPoolInfo.nPhysAddr = nPhysAddr;
            pIspChData->stIspStatsBufPoolInfo.nWidth = MVar8;
            pIspChData->stIspStatsBufPoolInfo.nHeight = u32InHeight;
            pIspChData->stIspStatsBufPoolInfo.nMiuAddr = nMiuAddr;
            pIspChData->stIspStatsBufPoolInfo.nPitch = MVar8;
            uVar7 = ((u32)(uVar7) / (u32)(uVar6));
            pvVar5 = BufPoolInit(uVar6,uVar7,PhysBase,pVirtBase,(((u64)(u32)(uVar2) << 32) | (u32)(uVar1)));
            pIspChData->hIspStatsBufPoolHnd = pvVar5;
            if (pvVar5 == (BufPoolHandle)0x0)
            {
                COMMON_ISP_StatsReleaseBuffer(pIspChData);
                return -1;
            }
        }
    }
    return 0;
}

void COMMON_ISP_SwitchIqPerFrameIndex(CommonIspChData_t *pIspChData)
{
    u32 uVar1;
    HalIspRegShadowPerFrame_t *p1;
    u64 uVar2;

    uVar2 = (((u64)((u32)(pIspChData->_uIspIqPerFrameActIndex + 1) % (u32)(9)) << 32) | ((u32)(pIspChData->_uIspIqPerFrameActIndex + 1) / (u32)(9)));
    uVar1 = (u32)(uVar2 >> 0x20);
    pIspChData->_uIspIqPerFrameActIndex = uVar1;
    if (uVar1 == 0)
    {
        p1 = pIspChData->tIqShdPerFrame + 8;
    }
    else
        p1 = (HalIspRegShadowPerFrame_t *) (pIspChData->tIq[2].tIqOutput.tMload.Shd.i6d_roi_gm + uVar1 * 0x8e2 + 0x296);
    CamOsMemcpy(pIspChData->tIqShdPerFrame + uVar1,p1,0x11c4);
}

void COMMON_ISP_ApplyBypassMode(CommonIspChData_t *pIspChData, MS_U16 nDgainMode)
{
    DRV_ISP_HANDLE pvVar1;
    u32 u32gain_p0_pre;
    IqWbgCfg_t tWbg;

    pvVar1 = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (pvVar1 != (DRV_ISP_HANDLE)0x0)
    {
        CamOsMemset(&tWbg,0,0x2c);
        if (nDgainMode == 0)
        {
            u32gain_p0_pre = 0;
        }
        else
        {
            u32gain_p0_pre = 0x400;
            tWbg.r_gain = 0x400;
            tWbg.gr_gain = 0x400;
            tWbg.gb_gain = 0x400;
            tWbg.b_gain = 0x400;
        }
        DRV_ISP_ApplyDGain(g_stDrvIspHnd + pIspChData->_uIspDevId,u32gain_p0_pre,u32gain_p0_pre, u32gain_p0_pre,u32gain_p0_pre,10);
        DRV_ISP_ApplyAwbGain(g_stDrvIspHnd + pIspChData->_uIspDevId,&tWbg,10);
        HalIspApplyIspBypassMode(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd);
    }
}

void COMMON_ISP_UpdateIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState)
{
    MS_BOOL MVar1;
    MS_U32 MVar2;
    u32 uVar3;
    u32 uVar4;
    IspAllStats_t *ptStats;
    u32 a;
    MI_BOOL bVar5;
    u64 uVar6;

    uVar3 = pIspChData->_uIspCus3aFlag;
    ptStats = NULL;
    if ((uVar3 & 0x100) != 0)
        ptStats = &pIspChData->_pstIspAllStatsRefBuf;
    if (eIspRunState == E_ISP_STATE_RUNTIME)
    {
        MVar1 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (MVar1 == 0)
        {
            bVar5 = 0;
            if ((int)(uVar3 << 0x1a) < 0)
                return;
        }
        else
        {
            MVar2 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId);
            if (MVar2 == 1)
                return;
            bVar5 = 0;
        }
    }
    else if (eIspRunState == E_ISP_STATE_SET_AWB)
    {
        bVar5 = pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE;
        MVar1 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
        if ((MVar1 != 0) && (MVar2 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId), 1 < MVar2))
            return;
    }
    else
    {
        bVar5 = 1;
        if (eIspRunState != E_ISP_STATE_INIT)
            return;
    }
    a = (u32)pIspChData->_u64IspFrameCount;
    uVar3 = pIspChData->stIsp3aFrameCntInfo.nIsp3aFramePeriodTotal;
    if (pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwbPerFrame <= a)
    {
        if (pIspChData->_bIspInject3aProc == 1)
        {
            uVar4 = 7;
        }
        else
            uVar4 = 4;
        pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoAwb = uVar4;
    }
    MVar1 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    uVar6 = (((u64)((u32)(a) % (u32)(uVar3)) << 32) | ((u32)(a) / (u32)(uVar3)));
    uVar3 = 1 << ((u32)(uVar6 >> 0x20) & 0xff);
    if (MVar1 != 0)
    {
        if (((uVar3 & pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoIq) != 0) || (bVar5))
            COMMON_ISP_SwitchIqIndex(pIspChData);
        COMMON_ISP_SwitchIqPerFrameIndex(pIspChData);
    }
    LIBCAMERA_CameraIspAlgoRefreshIqGainData(pIspChData);
    if (((uVar3 & pIspChData->stIsp3aFrameCntInfo.nIsp3aFrameCountDoIq) != 0) || (bVar5))
        LIBCAMERA_CameraIspAlgoDoIq(pIspChData,ptStats);
    LIBCAMERA_CameraIspAlgoDoIqPerFrame(pIspChData,ptStats);
    CameraISP_UpdateIqDirtyShd(pIspChData);
    COMMON_ISP_SyncIqShdPerFrame(pIspChData);
    pIspChData->tDbgInfo.nAwbR = (u32)pIspChData->tAwb.tAwbOutput.tGain.nRgain;
    pIspChData->tDbgInfo.nAwbGR = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGrgain;
    pIspChData->tDbgInfo.nAwbGB = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGbgain;
    pIspChData->tDbgInfo.nAwbB = (u32)pIspChData->tAwb.tAwbOutput.tGain.nBgain;
    uVar6 = (((u64)((u32)(a) % (u32)(6)) << 32) | ((u32)(a) / (u32)(6)));
    uVar4 = (u32)(uVar6 >> 0x20);
    pIspChData->tDbgInfo.nLastFrameIndex = uVar4;
    pIspChData->tDbgInfo.Shutter[uVar4] = pIspChData->tAe.tAeOutput.Shutter;
    pIspChData->tDbgInfo.SensorGain[uVar4] = pIspChData->tAe.tAeOutput.SensorGain;
    pIspChData->tDbgInfo.ColorTmp[uVar4] = (u32)pIspChData->tAwb.tAwbOutput.nColorTmp;
    COMMON_ISP_PROC_FrameMetaDataInfoSaveToPool(pIspChData);
}

int CameraIspAlgo_DoWdrStitchingLpf(IqCfgHandle ptIq, IspProcStitchWdrInfo *ptWdrInfo)
{
    DoIqStitchLPF(ptIq,(IqStitchInput_t *)ptWdrInfo);
    return 0;
}

void COMMON_ISP_3dnrUpdate(CommonIspChData_t *pIspChData)
{
    if (-1 < (int)(pIspChData->_u32IspPipeAction << 0x1e))
    {
        DRV_ISP_TnrRingChnSwitch(g_stDrvIspHnd + pIspChData->_uIspDevId,pIspChData->_uIspChnId);
        DRV_ISP_TnrRingChnRingUpdate(g_stDrvIspHnd + pIspChData->_uIspDevId,&pIspChData->_stIspMotCfgAttr, pIspChData->_stIspDnrCfgAttr.eCompressLevel);
        return;
    }
}

void COMMON_ISP_AeAwbIntsIssueWorkaround(CommonIspChData_t *pIspChData, MS_BOOL bIsRealtimeMode)
{
    if (pIspChData != NULL)
    {
        if (bIsRealtimeMode != 0)
            COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId,g_stCommonIspDev[pIspChData->_uIspDevId]._pstIspLocalCmdqHnd ,E_ISP_CMDQ_IF_CB_CMDQ);
        HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,2,1);
        if (bIsRealtimeMode == 0)
            COMMON_ISP_CmdqAddWaitEvent(pIspChData->_uIspDevId,E_ISP_CMDQ_IRQ_ISP_BUSY_RISING,0,0);
        HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,2,2);
        HalIspAeAwbIntWorkaround(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd,&pIspChData->_stIspCfgAttr);
        if (bIsRealtimeMode != 0)
        {
            COMMON_ISP_CmdqBuffKick(pIspChData->_uIspDevId);
            return;
        }
    }
}

void COMMON_ISP_3aIqCreate(CommonIspChData_t *pIspChData, IspAlgoInputHandle *pAlgoInputHandle)
{
    static const u32 s_au32Init[] = {1, 0, 0, 0, 0, 0x10, 0, 0, 0x10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xa, 0x2d, 0x3f, 0x47, 0x96, 0xc8, 0, 0};
    IqCfgHandle pvVar1;
    u32 uVar2;
    IqInfo_t *p0;
    int iVar3;
    IQDEBUG_t *p0_00;
    u64 uVar4;
    IQDEBUG_t tTempInitIqDbg;

    p0_00 = &pIspChData->tIq[0].tIqDbg;
    memcpy(&tTempInitIqDbg,(void *)s_au32Init,0x98);
    CamOsMemcpy(p0_00,&tTempInitIqDbg,0x98);
    pAlgoInputHandle->iq.nSize = 0xa8;
    pAlgoInputHandle->iq.nTotalGain = 0x400;
    pAlgoInputHandle->iq.nShutter = 0x8235;
    pAlgoInputHandle->iq.nIspGain = 0x400;
    pAlgoInputHandle->iq.nIspGainHDR = 0x400;
    pAlgoInputHandle->iq.nAwbGx1024 = 0x400;
    pAlgoInputHandle->iq.nAwbBx1024 = 0x400;
    pAlgoInputHandle->iq.nChipTemp = 0x24;
    pAlgoInputHandle->iq.nSensorTemp = 0x24;
    pAlgoInputHandle->iq.nWdrRatiox1024 = 0x400;
    pAlgoInputHandle->iq.nColorTemp = 0x16a8;
    pAlgoInputHandle->iq.nAwbRx1024 = 0x400;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[8] = 0x400;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[0] = 0x400;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[1] = 0;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[2] = 0;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[3] = 0;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[4] = 0x400;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[5] = 0;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[6] = 0;
    pAlgoInputHandle->iq.nMultiLS_CaliCCM[7] = 0;
    pAlgoInputHandle->iq.pNE0 = &pIspChData->IqNE0;
    pAlgoInputHandle->iq.nIrindex = 0;
    pAlgoInputHandle->iq.nCropSizeW = 0x780;
    pAlgoInputHandle->iq.tAvgs = NULL;
    pAlgoInputHandle->iq.pHdrStats = NULL;
    pAlgoInputHandle->iq.nMultiLS_CaliCCMUpdate = MS_FALSE;
    pAlgoInputHandle->iq.nCropSizeH = 0x438;
    pAlgoInputHandle->iq.nAvgBlkX = 0x10;
    pAlgoInputHandle->iq.nAvgBlkY = 0x10;
    pAlgoInputHandle->iq.tIQDebug = p0_00;
    pAlgoInputHandle->iq.pDefog = &pIspChData->Defog;
    pAlgoInputHandle->iq.pHDRDyn = &pIspChData->stIspIqHdr;
    pAlgoInputHandle->iq.nMode = IQ_MODE_NORMAL;
    if (pIspChData->tIq[0].hIq == (IqCfgHandle)0x0)
    {
        pvVar1 = IqInit(pIspChData->_pIsp3aCfgBufHnd,&pAlgoInputHandle->iq,&pIspChData->tIq[0].tIqOutput );
        pIspChData->tIq[0].hIq = pvVar1;
    }
    CamOsMemset(&pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tIsp.Shd.wbg,0,0x2c);
    uVar2 = pIspChData->_uIspIqActIndex;
    pIspChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.r_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nRgain;
    pIspChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.gr_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGrgain;
    pIspChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.gb_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nGbgain;
    pIspChData->tIq[uVar2].tIqOutput.tIsp.Shd.wbg.b_gain = (u32)pIspChData->tAwb.tAwbOutput.tGain.nBgain;
    uVar4 = (((u64)((u32)(uVar2 + 1) % (u32)(3)) << 32) | ((u32)(uVar2 + 1) / (u32)(3)));
    iVar3 = (int)(uVar4 >> 0x20);
    do
    {
        p0 = pIspChData->tIq + iVar3;
        iVar3 = iVar3 + 1;
        CamOsMemcpy(p0,pIspChData->tIq + pIspChData->_uIspIqActIndex,0x8900);
    } while (iVar3 != 3);
}

int COMMON_ISP_InitIspAttr(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId, CameraYuvOrder_e eYuvOrder, MS_U32 u32AllocFailStatus)
{
    static const u32 s_au32Init[] = {0, 8, 1, 8, 2, 8, 3, 8, 2, 0, 3, 1, 2, 2, 3, 3, 1, 4, 0, 5, 1, 6, 0, 7};
    Isp3aSource_t *pIVar1;
    Isp3aSource_t stAeSource = pIspChData->_stIspCfgAttr.aeSource;
    Isp3aSource_t stAwbSource = pIspChData->_stIspCfgAttr.awbSource;
    Isp3aSource_t stHistoSource = pIspChData->_stIspCfgAttr.histoSource;
    IspEarly3aDone_t stEarlyAwbDone = pIspChData->_stIspCfgAttr.earlyAwbDone;
    IspEarly3aDone_t *pIVar2;
    MS_BOOL MVar11;
    u32 uVar12;
    SEN_RGBIR SVar13;
    u32 uVar14;
    ISP_DATAPRECISION IVar15;
    u32 uVar16;
    IspAfSubWin_t *pIVar17;
    ISP_AWB_SOURCE_SELECT_e IVar18;
    u8 bVar19;
    u8 bVar20;
    u8 bVar21;
    u16 uVar22;
    RECT_t *p1;
    T_TABLE_FOR_BAYER_RGBIR tIspOpenAttrBayerIdToIspAttrId[12];

    bVar21 = stAeSource.select;
    bVar20 = stAwbSource.select;
    bVar19 = stHistoSource.select;
    uVar22 = stEarlyAwbDone.ratio;
    CamOsMemset(&pIspChData->_stIspCfgAttr,0,0x2b4);
    memcpy(tIspOpenAttrBayerIdToIspAttrId,(void *)s_au32Init,0x60);
    if (eBayerId == eCamerBayerID_Invalid)
    {
        pIspChData->_stIspCfgAttr.eSnrBayerID = BAYER_RG;
        SVar13 = RGBIR_NONE;
    }
    else
    {
        pIspChData->_stIspCfgAttr.eSnrBayerID = tIspOpenAttrBayerIdToIspAttrId[eBayerId].eBayer;
        SVar13 = tIspOpenAttrBayerIdToIspAttrId[eBayerId].eRgbIr;
    }
    pIspChData->_stIspCfgAttr.eSnrRgbIrId = SVar13;
    pIspChData->_stIspCfgAttr.eYuvOrder = (u32)((eYuvOrder & ~E_CAMERA_YUV422_YVYU) == E_CAMERA_YUV422_YUYV);
    switch (ePixelFmtDomain)
    {
        case eCameraPixelFmtDomain_Bayer8BPP:
            IVar15 = ISP_DATAPRECISION_8;
            break;
        case eCameraPixelFmtDomain_Bayer10BPP:
            IVar15 = ISP_DATAPRECISION_10;
            break;
        case eCameraPixelFmtDomain_Bayer12BPP:
            IVar15 = ISP_DATAPRECISION_12;
            break;
        case eCameraPixelFmtDomain_Bayer16BPP:
        case eCameraPixelFmtDomain_YUYV:
        case eCameraPixelFmtDomain_NV12:
            IVar15 = ISP_DATAPRECISION_16;
            break;
        case eCameraPixelFmtDomain_BayerFbc12:
            IVar15 = ISP_DATAPRECISION_FBC_12;
            break;
        default:
            goto LAB_60035b78;
    }
    pIspChData->_stIspCfgAttr.eIspDataPrecision = IVar15;
LAB_60035b78:
    MVar11 = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
    if (MVar11 == 0)
    {
        pIspChData->_stIspCfgAttr.tCrop.x = 0;
        pIspChData->_stIspCfgAttr.tCrop.y = 0;
        pIspChData->_stIspCfgAttr.tCrop.h = u32InHeight;
        pIspChData->_stIspCfgAttr.tCrop.w = u32InWidth;
        pIspChData->_stIspCfgAttr.u16IQWidth = (u16)u32InWidth;
        pIspChData->_stIspCfgAttr.u16IQHeight = (u16)u32InHeight;
    }
    else
    {
        pIspChData->_stIspCfgAttr.tCrop.h = u32InHeight;
        pIspChData->_stIspCfgAttr.tCrop.w = u32InWidth;
        pIspChData->_stIspCfgAttr.tCrop.x = 0;
        pIspChData->_stIspCfgAttr.tCrop.y = 0;
        pIspChData->_stIspCfgAttr.u16IQWidth = (u16)u32InHeight;
        pIspChData->_stIspCfgAttr.u16IQHeight = (u16)u32InWidth;
    }
    p1 = &pIspChData->_stIspCfgAttr.tCrop;
    pIspChData->_stIspCfgAttr.u16InWidth = (u16)pIspChData->_stIspSnrInfo.nWidth;
    pIspChData->_stIspCfgAttr.u16InHeight = (u16)pIspChData->_stIspSnrInfo.nHeight;
    pIspChData->_stIspCfgAttr.u8IspAckTie1Mask = pstCommonIspChnRes->stMhalIspInputCfg.u8ForceIspAckTieMask;
    MVar11 = COMMON_ISP_IsYuv(ePixelFmtDomain,pIspChData);
    pIspChData->_stIspCfgAttr._bIsDomainYUV = MVar11;
    CamOsMemcpy(&pIspChData->_stIspCfgAttr.tAeWinCrop,p1,0x10);
    CamOsMemcpy(&pIspChData->_stIspCfgAttr.tAwbWinCrop,p1,0x10);
    uVar16 = pIspChData->_uIspCtrlFlag;
    pIspChData->_stIspCfgAttr.bAeEnable = (u8)((uVar16 << 0x1b) >> 0x1f);
    pIspChData->_stIspCfgAttr.bAwbEnable = (u8)((uVar16 << 0x1a) >> 0x1f);
    pIspChData->_stIspCfgAttr.bAfEnable = (u8)((uVar16 << 0x19) >> 0x1f);
    uVar12 = IspLogGetEn();
    if ((int)(uVar12 << 0x1f) < 0)
        CamOsPrintf("[%s] Ae:%d, Awb:%d, Af:%d\n","COMMON_ISP_InitIspAttr", (u32)pIspChData->_stIspCfgAttr.bAeEnable, (u32)pIspChData->_stIspCfgAttr.bAwbEnable, (u32)pIspChData->_stIspCfgAttr.bAfEnable);
    uVar12 = IspLogGetEn();
    if ((int)(uVar12 << 0x1c) < 0)
        CamOsPrintf("\0014In(%d, %d), Crop(%d, %d), IQ(%d, %d), ROT=%d\n", (u32)pIspChData->_stIspCfgAttr.u16InWidth, (u32)pIspChData->_stIspCfgAttr.u16InHeight,pIspChData->_stIspCfgAttr.tCrop.w, pIspChData->_stIspCfgAttr.tCrop.h,(u32)pIspChData->_stIspCfgAttr.u16IQWidth, (u32)pIspChData->_stIspCfgAttr.u16IQHeight,pIspChData->_eIspRotationType);
    CamOsMemset(&pIspChData->_stIspCfgAttr.tAeWin,0,0xc);
    pIspChData->_stIspCfgAttr.tAeWin.u2BlkNum_x = 0x20;
    pIspChData->_stIspCfgAttr.tAeWin.u2BlkNum_y = 0x20;
    CamOsMemset(&pIspChData->_stIspCfgAttr.tAwbWin,0,0xe);
    pIspChData->_stIspCfgAttr.tAwbWin.u2BlkNum_x = 0x80;
    pIspChData->_stIspCfgAttr.tAwbWin.u2BlkNum_y = 0x5a;
    CamOsMemset(&pIspChData->_stIspCfgAttr.tAfWin,0,0x10c);
    pIspChData->_stIspCfgAttr.tAfWin.u16AfRoiMode = 0;
    pIspChData->_stIspCfgAttr.tAfWin.u16VerticalBlockNum = 1;
    uVar12 = 0;
    pIVar17 = pIspChData->_stIspCfgAttr.tAfWin.AfSubWin;
    do
    {
        uVar16 = (uVar12 & 3) * 0x100;
        pIVar17->x_start = uVar16;
        pIVar17->x_end = uVar16 + 0xff;
        uVar14 = uVar12 >> 2;
        uVar12 = uVar12 + 1;
        uVar16 = uVar14 * 0x100;
        pIVar17->y_start = uVar16;
        pIVar17->y_end = uVar16 + 0xff;
        pIVar17 = pIVar17 + 1;
    } while (uVar12 != 0x10);
    CamOsMemset(&pIspChData->_stIspCfgAttr.tAfFilterAttr,0,0x54);
    CamOsMemset(&pIspChData->_stIspCfgAttr.tAfFilterSq,0,0x5a);
    CamOsMemset(&pIspChData->_stIspCfgAttr.tAfYParam,0,3);
    MVar11 = COMMON_ISP_IsEnableHdrPipe(pIspChData->_eIspRunMode);
    if (MVar11 == 0)
    {
        pIspChData->_stIspCfgAttr.u8AfSource = 0;
        if (stAeSource.dirty == 0)
            bVar21 = 5;
        pIVar1 = &pIspChData->_stIspCfgAttr.aeSource;
        pIVar1->select = bVar21;
        pIVar1->dirty = pIspChData->_stIspCfgAttr.aeSource.dirty;
        if (stAwbSource.dirty == 0)
            bVar20 = 4;
        pIVar1 = &pIspChData->_stIspCfgAttr.awbSource;
        pIVar1->select = bVar20;
        pIVar1->dirty = pIspChData->_stIspCfgAttr.awbSource.dirty;
        if (stHistoSource.dirty == 0)
            bVar19 = 5;
        pIVar1 = &pIspChData->_stIspCfgAttr.histoSource;
        pIVar1->select = bVar19;
        pIVar1->dirty = pIspChData->_stIspCfgAttr.histoSource.dirty;
    }
    else
    {
        if (stAeSource.dirty == 0)
            bVar21 = 7;
        pIVar1 = &pIspChData->_stIspCfgAttr.aeSource;
        pIVar1->select = bVar21;
        pIVar1->dirty = pIspChData->_stIspCfgAttr.aeSource.dirty;
        if (stAwbSource.dirty == 0)
            bVar20 = 6;
        pIVar1 = &pIspChData->_stIspCfgAttr.awbSource;
        pIVar1->select = bVar20;
        pIVar1->dirty = pIspChData->_stIspCfgAttr.awbSource.dirty;
        if (stHistoSource.dirty == 0)
            bVar19 = 7;
        pIVar1 = &pIspChData->_stIspCfgAttr.histoSource;
        pIVar1->select = bVar19;
        pIVar1->dirty = pIspChData->_stIspCfgAttr.histoSource.dirty;
        pIspChData->_stIspCfgAttr.u8AfSource = 0;
    }
    IVar18 = pIspChData->_stIspCfgAttr.awbSource.select;
    pIspChData->_eIspAwbSrcSel = IVar18;
    pIspChData->_eIspAwbSrcSelDefSe = E_AWB_SOURCE_P0_OBC_BF_HDR;
    pIspChData->_eIspAwbSrcSelDefLe = IVar18;
    pIspChData->_eIspHistoSrcSel = pIspChData->_stIspCfgAttr.histoSource.select;
    if (stEarlyAwbDone.dirty == 0)
        uVar22 = 100;
    pIVar2 = &pIspChData->_stIspCfgAttr.earlyAwbDone;
    pIVar2->ratio = uVar22;
    pIVar2->dirty = pIspChData->_stIspCfgAttr.earlyAwbDone.dirty;
    pIspChData->bIsInsideLdcUsed = pstCommonIspChnRes->bLdcEnable;
    return 0;
}

MS_BOOL COMMON_ISP_DumpDebugInfo(MI_U32 uDevId)
{
    MS_BOOL MVar1;
    u32 uVar2;
    DRV_ISP_HANDLE pvVar3;
    int iVar4;

    if (uDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        pvVar3 = COMMON_ISP_GetDrvHnd(0);
        if (pvVar3 == (DRV_ISP_HANDLE)0x0)
        {
            iVar4 = 0xff;
        }
        else
        {
            HalIspDebug(0);
            iVar4 = 0;
        }
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        MVar1 = iVar4 == 0;
    }
    else
    {
        uVar2 = IspLogGetEn();
        MVar1 = (MS_BOOL)(uVar2 & 2);
        if ((uVar2 & 2) != 0)
        {
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n","COMMON_ISP_DumpDebugInfo",uDevId);
            MVar1 = 0;
        }
    }
    return MVar1;
}

int COMMON_ISP_BindVifWdma2IspDevice(MS_U32 nVpeBindWdmaId, MS_U32 nIspDevId)
{
    u32 uVar1;
    ISPSCL_ISRCB_Handle pvVar2;
    int iVar3;

    if (nVpeBindWdmaId < 0xc)
    {
        g_u32Wdma2IspDevIdMap[nVpeBindWdmaId] = (u32)(nIspDevId == 0);
        if (g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId] == (ISRCB_Handle)0x0)
        {
            uVar1 = IspLogGetEn();
            if ((int)(uVar1 << 0x1f) < 0)
                CamOsPrintf("[%s] BindId=%d\n","COMMON_ISP_BindVifWdma2IspDevice",nVpeBindWdmaId);
            pvVar2 = g_mi_vif_internal_apis.ISPSCL_ISRCB_RegisterCallback (0,nVpeBindWdmaId + eISRCB_ID_ISPSCL_WDMA0_HIT_LINE_CNT, COMMON_ISP_PROC_SensorFrameDoneISR,(void *)nVpeBindWdmaId, (void *)nIspDevId);
            g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId] = pvVar2;
        }
        iVar3 = 0;
    }
    else
        iVar3 = -1;
    return iVar3;
}

int COMMON_ISP_UnbindVifWdma2IspDevice(MS_U32 nVpeBindWdmaId)
{
    ISPSCL_ISRCB_Handle pvVar1;
    int iVar2;

    if (nVpeBindWdmaId < 0xc)
    {
        pvVar1 = g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId];
        g_u32Wdma2IspDevIdMap[nVpeBindWdmaId] = 0;
        iVar2 = 0;
        if (pvVar1 != (ISPSCL_ISRCB_Handle)0x0)
        {
            g_mi_vif_internal_apis.ISPSCL_ISRCB_UnRegisterCallback(pvVar1);
            iVar2 = 0;
            g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId] = (ISRCB_Handle)0x0;
        }
    }
    else
        iVar2 = -1;
    return iVar2;
}

void COMMON_ISP_ChnClose(CommonIspChData_t *pIspChData, IspCloseState_e eIspCloseState)
{
    MS_BOOL MVar1;
    u32 uVar2;
    u32 uVar3;

    uVar3 = eIspCloseState - E_ISP_CLOSE_STATE_DISABLE;
    COMMON_ISP_UnbindVifWdma2IspDevice(pIspChData->_uIspWdmaBindId);
    if (uVar3 < 2)
    {
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData,E_ALGO_TYPE_AE,0);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData,E_ALGO_TYPE_AWB,0);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData,E_ALGO_TYPE_AF,0);
        LIBCAMERA_CameraIspAlgo3aIqDeInit(pIspChData);
        COMMON_ISP_Sync3aDeInit(pIspChData);
    }
    COMMON_ISP_EnableChnCus3A(pIspChData->_uIspDevId,pIspChData->_uIspChnId,0);
    COMMON_ISP_SetBypassCus3A(pIspChData->_uIspDevId,pIspChData->_uIspChnId,7,0);
    IspMidWorkFlush(&pIspChData->_stIspIqWQ);
    if (uVar3 < 2)
    {
        IspMidWorkDestroy(&pIspChData->_stIspIqWQ);
        if (eIspCloseState != E_ISP_CLOSE_STATE_DESTROY)
            goto LAB_6003603a;
    }
    else if ((eIspCloseState != E_ISP_CLOSE_STATE_REOPEN) || (MVar1 = COMMON_ISP_IsRealtimeMode (pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID), MVar1 == 0))
        goto LAB_6003603a;
    COMMON_ISP_WdrDeInit(pIspChData);
    COMMON_ISP_3dnrDeInit(pIspChData);
    COMMON_ISP_HdrPipeDeInit(pIspChData);
    DRV_ISP_DMA_ExtWdmaActDisable(g_stDrvIspHnd + pIspChData->_uIspDevId,ISP_WDMA_ISP_OUT,1);
    DRV_ISP_3aStatisticDisable(g_stDrvIspHnd + pIspChData->_uIspDevId);
    COMMON_ISP_InsideLdcOffline(pIspChData);
    COMMON_ISP_InsideLdcDeinit(pIspChData);
    uVar2 = pIspChData->_uIspDevId;
    MVar1 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
    DRV_ISP_PowerOff(uVar2,g_stDrvIspHnd + uVar2,MVar1);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_3DNR,NULL);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_HDR,NULL);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_ROT,NULL);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_TNR,NULL);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId,E_ISP_MODULE_WDR,NULL);
LAB_6003603a:
    COMMON_ISP_MloadDeInit(pIspChData);
    COMMON_ISP_WdrReleaseBuffer(pIspChData);
    COMMON_ISP_3dnrReleaseBuffer(pIspChData,1,1);
    COMMON_ISP_HdrPipeReleaseBuffer(pIspChData);
    if (uVar3 < 2)
    {
        COMMON_ISP_StatsReleaseBuffer(pIspChData);
        MVar1 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
        uVar2 = 0;
        if (MVar1 != 0)
            uVar2 = pIspChData->_uIspSensorBindId;
        if (pIspChData->_pIsp3aCfgBufHnd != (ISP_CFG_BUF_HANDLE)0x0)
            LIBCAMERA_CameraIspAlgoUnloadIqFile(pIspChData->_uIspDevId,uVar2,&pIspChData->_pIsp3aCfgBufHnd);
        COMMON_ISP_InsideLdcDeinit(pIspChData);
        if (eIspCloseState == E_ISP_CLOSE_STATE_DESTROY)
            COMMON_ISP_CmdqReleaseBuffer(pIspChData);
        pIspChData->_bIspChnEn = 0;
        g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[pIspChData->_uIspChnId] = NULL;
        if (pIspChData != NULL)
        {
            CamOsMemRelease(pIspChData);
            return;
        }
    }
    else
    {
        BufPoolFlush(pIspChData->hIspStatsBufPoolHnd);
        pIspChData->hIspStatsBufWorkingHnd = (BufHandle)0x0;
        pIspChData->hIspStatsBufFinishedHnd = (BufHandle)0x0;
    }
}

MS_BOOL COMMON_ISP_Create(MI_ISP_IMPL_ChnRes_t *pstCommonIspChnRes, MI_ISP_IMPL_SubChnRes_t *pstCommonIspSubChnRes, MI_ISP_ChannelAttr_t *pstChAttr)
{
    static const u32 s_au32Init[] = {0, 8, 1, 8, 2, 8, 3, 8, 2, 0, 3, 1, 2, 2, 3, 3, 1, 4, 0, 5, 1, 6, 0, 7};
    MS_BOOL MVar1;
    u32 uVar2;
    MS_U32 nSensorId;
    MS_U32 v2;
    MI_S32 MVar3;
    CameraBayerID_e CVar4;
    int iVar5;
    SEN_RGBIR SVar6;
    MI_U32 MVar7;
    CommonIspChData_t *pIspChData;
    u32 nCh;
    T_TABLE_FOR_BAYER_RGBIR tIspOpenAttrBayerIdToIspAttrId[12];

    if (pstCommonIspSubChnRes == NULL)
        return 0;
    if ((pstCommonIspSubChnRes->u32MhalDevId != 0) || (3 < pstCommonIspSubChnRes->u32MhalChnId))
    {
        uVar2 = IspLogGetEn();
        if (-1 < (int)(uVar2 << 0x1e))
            return 0;
        CamOsPrintf("[%s] ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_Create", pstCommonIspSubChnRes->u32MhalDevId,pstCommonIspSubChnRes->u32MhalChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    uVar2 = IspLogGetEn();
    if ((int)(uVar2 << 0x1f) < 0)
        CamOsPrintf("[%s] DevId=%d, ChnId=%d .........>>>>>>\n","COMMON_ISP_Create", pstCommonIspSubChnRes->u32MhalDevId,pstCommonIspSubChnRes->u32MhalChnId);
    if (g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId]._pIspChDatas [pstCommonIspSubChnRes->u32MhalChnId] == NULL)
    {
        pIspChData = CamOsMemAlloc(0x3fe10);
        if (pIspChData == NULL)
        {
            uVar2 = IspLogGetEn();
            if ((uVar2 & 1) == 0)
            {
                MVar1 = 0;
            }
            else
            {
                CamOsPrintf("\0013[%s] Allocate ISP channel data failed\n","COMMON_ISP_Create");
                MVar1 = 0;
            }
            goto LAB_600362d6;
        }
        CamOsMemset(pIspChData,0,0x3fe10);
        g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId]._pIspChDatas [pstCommonIspSubChnRes->u32MhalChnId] = pIspChData;
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1c) < 0)
            CamOsPrintf("\0014ChData area = %d",0x3fe10);
        pIspChData->_uIspDevId = pstCommonIspSubChnRes->u32MhalDevId;
        pIspChData->_uIspChnId = pstCommonIspSubChnRes->u32MhalChnId;
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("\0014[%s] DevId=%d, ChnId=%d ChnData should not exist at this time!\n", "COMMON_ISP_Create",pstCommonIspSubChnRes->u32MhalDevId, pstCommonIspSubChnRes->u32MhalChnId);
        pIspChData = g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId]._pIspChDatas [pstCommonIspSubChnRes->u32MhalChnId];
    }
    pIspChData->_uIspCtrlFlag = 0xf;
    nSensorId = COMMON_ISP_MHalSensorBindIdToIspSensorBindId(pstCommonIspSubChnRes->stMhalIspInputCfg.eSensorBind);
    v2 = COMMON_ISP_GetVifChBySensorId(nSensorId);
    MVar1 = COMMON_ISP_SensorBindExist(nSensorId);
    nCh = 0;
    if (MVar1 != 0)
        nCh = nSensorId;
    MVar1 = COMMON_ISP_SensorBindExist(nSensorId);
    if (MVar1 == 0)
    {
        if ((int)pstCommonIspSubChnRes->stMhalIspInputCfg.eSensorBind < 0)
            pIspChData->_uIspCtrlFlag = pIspChData->_uIspCtrlFlag | 0x70;
    }
    else
    {
        pIspChData->_uIspCtrlFlag = pIspChData->_uIspCtrlFlag | 0x70;
        MVar3 = g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn (v2,&pIspChData->_stIspSnrInfo);
        if ((MVar3 != 0) && (uVar2 = IspLogGetEn(), (int)(uVar2 << 0x1f) < 0))
            CamOsPrintf("[%s] Line:%d, DrvSensorGetXXX FAIL! nVifCh = %d\n","COMMON_ISP_Create",0x1b37,v2) ;
        pIspChData->_stIspSnrShutterInfo.min = pIspChData->_stIspSnrInfo.u32AEShutter_min;
        pIspChData->_stIspSnrShutterInfo.max = pIspChData->_stIspSnrInfo.u32AEShutter_max;
        pIspChData->_stIspSnrShutterInfo.step = pIspChData->_stIspSnrInfo.u32AEShutter_step;
        pIspChData->_u32IspSnrMinGainInfo = pIspChData->_stIspSnrInfo.u32AEGain_min;
        pIspChData->_u32IspSnrMaxGainInfo = pIspChData->_stIspSnrInfo.u32AEGain_max;
        CVar4 = COMMON_ISP_MiPixelFormatToBayerId(pstCommonIspSubChnRes->stMhalIspInputCfg.ePixelFormat);
        memcpy(tIspOpenAttrBayerIdToIspAttrId,(void *)s_au32Init,0x60);
        if (CVar4 == eCamerBayerID_Invalid)
        {
            pIspChData->_stIspCfgAttr.eSnrBayerID = BAYER_RG;
            SVar6 = RGBIR_NONE;
        }
        else
        {
            pIspChData->_stIspCfgAttr.eSnrBayerID = tIspOpenAttrBayerIdToIspAttrId[CVar4].eBayer;
            SVar6 = tIspOpenAttrBayerIdToIspAttrId[CVar4].eRgbIr;
        }
        pIspChData->_stIspCfgAttr.eSnrRgbIrId = SVar6;
    }
    COMMON_ISP_Sync3aInit(pIspChData,pstCommonIspChnRes->eIspChGroup,pstChAttr->u32Sync3AType);
    iVar5 = LIBCAMERA_CameraIspAlgoLoadIqFile(pstCommonIspSubChnRes->u32MhalDevId,nCh,&pIspChData->_pIsp3aCfgBufHnd);
    if (iVar5 == 0)
    {
        MVar1 = COMMON_ISP_SensorBindExist(nSensorId);
        if (MVar1 == 0)
        {
            pIspChData->tAe.tAeOutput.Shutter = 300;
            MVar7 = 0x400;
        }
        else
        {
            pIspChData->tAe.tAeOutput.Shutter = pIspChData->_stIspSnrInfo.u32ShutterUs;
            MVar7 = pIspChData->_stIspSnrInfo.u32SensorGainX1024;
        }
        pIspChData->tAe.tAeOutput.SensorGain = MVar7;
        pIspChData->tAe.tAeOutput.IspGain = 0x400;
        pIspChData->tAe.tAeOutput.ShutterHDR = 0x1e;
        pIspChData->tAe.tAeOutput.SensorGainHDR = 0x400;
        pIspChData->tAe.tAeOutput.IspGainHDR = 0x400;
        pIspChData->tAwb.tAwbOutput.tGain.nRgain = 0x400;
        pIspChData->tAwb.tAwbOutput.tGain.nGrgain = 0x400;
        pIspChData->tAwb.tAwbOutput.tGain.nGbgain = 0x400;
        pIspChData->tAwb.tAwbOutput.tGain.nBgain = 0x400;
        if ((pstChAttr->stIspCustIqParam.stVersion.u32Size != 0) && (pstChAttr->stIspCustIqParam.stVersion.u32Revision == 1))
            LIBCAMERA_CameraIspAlgoSnrEarlyInitParam((MasterEarlyInitParam_t *)pstChAttr->stIspCustIqParam.stVersion.u8Data,pIspChData );
        COMMON_ISP_EnableChnCus3A(pstCommonIspSubChnRes->u32MhalDevId,pstCommonIspSubChnRes->u32MhalChnId, g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId]._uIspCus3aFlags [pstCommonIspSubChnRes->u32MhalChnId]);
        pIspChData->_uIspSensorBindId = nSensorId;
        COMMON_ISP_3aIqCreate(pIspChData,g_stIspAlgoInputHnd + pstCommonIspSubChnRes->u32MhalDevId);
        CamOsPrintf("%s Load iq file SUCCESS\n","COMMON_ISP_Create");
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData,E_ALGO_TYPE_AE,1);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData,E_ALGO_TYPE_AWB,1);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData,E_ALGO_TYPE_AF,1);
    }
    else
    {
        pIspChData->tIq[0].tIqOutput.tIsp.Shd.wbg.r_gain = 0x400;
        pIspChData->tIq[0].tIqOutput.tIsp.Shd.wbg.gr_gain = 0x400;
        pIspChData->tIq[0].tIqOutput.tIsp.Shd.wbg.gb_gain = 0x400;
        pIspChData->tIq[0].tIqOutput.tIsp.Shd.wbg.b_gain = 0x400;
        pIspChData->tIq[0].tIqOutput.tIsp.Shd.isp_gain_p0 = 0x400;
        pIspChData->tIq[0].tIqOutput.tIsp.Shd.isp_gain_p1 = 0x400;
        pIspChData->tIq[0].tIqOutput.tIsp.Shd.isp_gain_post = 0x400;
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("\0013[%s] Load iq file FAIL\n","COMMON_ISP_Create");
        CamOsPrintf("%s Load iq file FAIL\n","COMMON_ISP_Create");
    }
    MVar1 = 1;
LAB_600362d6:
    CamOsMutexUnlock(&g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId].stIspMutexLock);
    return MVar1;
}

MS_BOOL COMMON_ISP_Open(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes)
{
    MI_BOOL bVar1;
    MS_BOOL MVar2;
    u32 uVar3;
    DRV_ISP_HANDLE pvVar4;
    HAL_ISP_HANDLE v2;
    char *p0;
    CameraPixelFmtDomain_e ePixelFmtDomain;
    CameraBayerID_e eBayerId;
    CameraYuvOrder_e eYuvOrder;
    MI_U32 MVar5;
    MS_U32 MVar6;
    CommonIspChData_t *pCVar7;
    CommonIspChData_t *pIspChData;
    int iVar8;
    MI_SYS_PixelFormat_e eFmt;
    u32 uVar9;
    MS_U32 MVar10;
    u32 uVar11;
    u32 u32InWidth;
    u32 uVar12;
    u8 u8PlaneID;
    u32 u32VifChn;
    u32 u8GroupID;

    if (pstCommonIspChnRes != NULL)
    {
        if ((pstCommonIspChnRes->u32MhalDevId == 0) && (pstCommonIspChnRes->u32MhalChnId < 4))
        {
            CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
            {
                MVar6 = pstCommonIspChnRes->u32MhalDevId;
                pvVar4 = COMMON_ISP_GetDrvHnd(MVar6);
                v2 = COMMON_ISP_GetHalHnd(MVar6);
                CamOsPrintf("[%s] Drv DrvHnd=0x%x, HalHnd=0x%x .........>>>>>>\n","COMMON_ISP_Open", (u32)pvVar4,(u32)v2);
            }
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1f) < 0)
                CamOsPrintf("[%s] Def DrvHnd=0x%x, HalHnd=0x%x .........>>>>>>\n","COMMON_ISP_Open", (u32)(g_stDrvIspHnd + pstCommonIspChnRes->u32MhalDevId), (u32)g_stDrvIspHnd[pstCommonIspChnRes->u32MhalDevId].hHalIspHnd);
            pvVar4 = COMMON_ISP_GetDrvHnd(pstCommonIspChnRes->u32MhalDevId);
            if (pvVar4 == (DRV_ISP_HANDLE)0x0)
            {
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1e) < 0)
                {
                    p0 = "[%s] DrvHnd NULL\n";
                LAB_600364f0:
                    CamOsPrintf(p0,"COMMON_ISP_Open");
                }
            LAB_600364d0:
                iVar8 = 0xff;
            }
            else
            {
                HalIspCheckChipCapability(pstCommonIspChnRes->stMhalIspInputCfg.u32Width, pstCommonIspChnRes->stMhalIspInputCfg.u32Height);
                pIspChData = g_stCommonIspDev[pstCommonIspChnRes->u32MhalDevId]._pIspChDatas [pstCommonIspChnRes->u32MhalChnId];
                if (pIspChData == NULL)
                {
                    uVar3 = IspLogGetEn();
                    if ((int)(uVar3 << 0x1f) < 0)
                        CamOsPrintf("\0014[%s] DevId=%d, ChnId=%d ChnData should be created at this time!\n", "COMMON_ISP_Open",pstCommonIspChnRes->u32MhalDevId, pstCommonIspChnRes->u32MhalChnId);
                    pIspChData = CamOsMemAlloc(0x3fe10);
                    if (pIspChData == NULL)
                    {
                        uVar3 = IspLogGetEn();
                        if ((int)(uVar3 << 0x1f) < 0)
                        {
                            p0 = "\0013[%s] Allocate ISP channel data failed\n";
                            goto LAB_600364f0;
                        }
                        goto LAB_600364d0;
                    }
                    CamOsMemset(pIspChData,0,0x3fe10);
                    g_stCommonIspDev[pstCommonIspChnRes->u32MhalDevId]._pIspChDatas [pstCommonIspChnRes->u32MhalChnId] = pIspChData;
                    uVar3 = IspLogGetEn();
                    if ((int)(uVar3 << 0x1c) < 0)
                        CamOsPrintf("\0014ChData area = %d",0x3fe10);
                }
                MVar10 = pstCommonIspChnRes->u32MhalDevId;
                MVar6 = COMMON_ISP_ChnOpenedNum(MVar10);
                if (MVar6 == 0)
                {
                    if ((pstCommonIspChnRes->stMhalIspAlloc.alloc == NULL) || (pstCommonIspChnRes->stMhalIspAlloc.free == NULL))
                    {
                        uVar3 = IspLogGetEn();
                        if ((int)(uVar3 << 0x1f) < 0)
                            CamOsPrintf("[%s] New MemAlloc=NULL\n","COMMON_ISP_Open");
                    }
                    else
                    {
                        CamOsMemcpy(&g_stCommonIspDev[MVar10]._stIspMemAlloc,&pstCommonIspChnRes->stMhalIspAlloc ,0x14);
                        uVar3 = IspLogGetEn();
                        if ((int)(uVar3 << 0x1f) < 0)
                            CamOsPrintf("[%s] New MemAlloc=0x%x, alloc=0x%x, free=0x%x ~~~~~~\n","COMMON_ISP_Open" ,(u32)pstCommonIspChnRes->stMhalIspAlloc.alloc, (u32)pstCommonIspChnRes->stMhalIspAlloc.free, (u32)pstCommonIspChnRes->stMhalIspAlloc.map);
                    }
                }
                uVar3 = pstCommonIspChnRes->stMhalIspInputCfg.u32RdmaHwStartOffsetX;
                uVar11 = pstCommonIspChnRes->stMhalIspInputCfg.u32Width;
                eFmt = pstCommonIspChnRes->stMhalIspInputCfg.ePixelFormat;
                if (0x3f < uVar3)
                    uVar3 = 0;
                u32InWidth = uVar11;
                if (uVar3 < uVar11)
                    u32InWidth = uVar11 - uVar3;
                if (uVar11 <= uVar3)
                    u32InWidth = 0;
                ePixelFmtDomain = COMMON_ISP_MiPixelFormatToDomain(eFmt,pstCommonIspChnRes->stMhalIspInputCfg.eDataPrecision, pstCommonIspChnRes->stMhalIspInputCfg.eInput, pstCommonIspChnRes->stMhalIspInputCfg.u32DmaFbcEnable);
                MVar10 = pstCommonIspChnRes->stMhalIspInputCfg.u32Height;
                eBayerId = COMMON_ISP_MiPixelFormatToBayerId(eFmt);
                eYuvOrder = COMMON_ISP_MiPixelFormatToYuvOrder(eFmt,NULL,NULL);
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1f) < 0)
                    CamOsPrintf("[%s][MI] Input:%d, Hdr:%d, 3dnr:%d\n","COMMON_ISP_Open", pstCommonIspChnRes->stMhalIspInputCfg.eInput, pstCommonIspChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode, pstCommonIspChnRes->stMhalIspInputCfg.u323DNRLevel);
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1f) < 0)
                    CamOsPrintf("[%s][MI] PixelFmt:%d, Data:%d, Fbc:%d\n","COMMON_ISP_Open", pstCommonIspChnRes->stMhalIspInputCfg.ePixelFormat, pstCommonIspChnRes->stMhalIspInputCfg.eDataPrecision, pstCommonIspChnRes->stMhalIspInputCfg.u32DmaFbcEnable);
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1f) < 0)
                    CamOsPrintf("[%s] W=%d, H=%d, PixelFmtDomain=%d, BayerId=%d, YuvOrder=%d\n", "COMMON_ISP_Open",u32InWidth,MVar10,ePixelFmtDomain,eBayerId,eYuvOrder);
                COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId,NULL,E_ISP_CMDQ_IF_CB_RIU);
                MVar2 = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
                if (MVar2 != 0)
                {
                    COMMON_ISP_MaskIspInput(pIspChData->_uIspDevId,NULL,0xffffffff,1,0);
                    MVar2 = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
                    if (MVar2 != 0)
                    {
                        uVar3 = DRV_ISP_VifGetInputMask(g_stDrvIspHnd + pIspChData->_uIspDevId);
                        uVar11 = IspLogGetEn();
                        if ((uVar11 & 1) != 0)
                            CamOsPrintf("\n===== [%s] VifMask:%x\n","COMMON_ISP_Open",uVar3 & 0xffff);
                        if (((uVar3 & 0xffff) != 0xff) && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1f) < 0))
                            CamOsPrintf("\n ------[%s] Warning : VifMask config may NOT correct !!!!!! ------\n", "COMMON_ISP_Open");
                    }
                }
                if (pIspChData->_bIspChnEn == 0)
                {
                    uVar3 = IspLogGetEn();
                    if ((int)(uVar3 << 0x1f) < 0)
                        CamOsPrintf("=== New-Open ===\n");
                    IspMidWorkCreate(&pIspChData->_stIspIqWQ);
                    MVar2 = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
                    if ((MVar2 != 0) && (MVar6 != 0))
                    {
                        iVar8 = 0;
                        do
                        {
                            pCVar7 = g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[iVar8];
                            if ((pCVar7 != NULL) && (pCVar7->_bIspChnEn != 0))
                            {
                                pCVar7->_u32IspPipeAction = 0x13;
                                g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[iVar8]->_stIspRotCfgParam. u32RotAction = 3;
                                g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[iVar8]->_stIspRotCfgParam. u32RotFrameCount = 0;
                            }
                            iVar8 = iVar8 + 1;
                        } while (iVar8 != 4);
                        DRV_ISP_WORK_ThreadWqFlush(pIspChData->_uIspDevId);
                    }
                }
                else
                {
                    uVar3 = IspLogGetEn();
                    if ((int)(uVar3 << 0x1f) < 0)
                        CamOsPrintf("=== Re-Open ===\n");
                    if (MVar6 == 1)
                        DRV_ISP_WORK_ThreadWqFlush(pIspChData->_uIspDevId);
                    COMMON_ISP_ChnClose(pIspChData,E_ISP_CLOSE_STATE_REOPEN);
                }
                COMMON_ISP_InitChnSensor(pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,ePixelFmtDomain,eBayerId);
                MVar2 = COMMON_ISP_IsBayer(ePixelFmtDomain,pIspChData);
                MVar2 = HalIspIsModuleDomainSupported(E_ISP_MODULE_ROT,MVar2);
                if ((MVar2 == 0) || (iVar8 = COMMON_ISP_RotAllocateBuffer(pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,0), iVar8 != -1))
                {
                    uVar3 = 0;
                }
                else
                    uVar3 = 4;
                MVar2 = COMMON_ISP_IsBayer(ePixelFmtDomain,pIspChData);
                MVar2 = HalIspIsModuleDomainSupported(E_ISP_MODULE_3DNR,MVar2);
                if ((MVar2 != 0) && (iVar8 = COMMON_ISP_3dnrAllocateBuffer (pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,uVar3), iVar8 == -1))
                {
                    MVar2 = HalIspIsModuleAfterRot(E_ISP_MODULE_3DNR);
                    if (MVar2 == 0)
                    {
                        uVar3 = 0x14;
                    }
                    else
                        uVar3 = uVar3 | 0x10;
                }
                MVar2 = COMMON_ISP_IsBayer(ePixelFmtDomain,pIspChData);
                MVar2 = HalIspIsModuleDomainSupported(E_ISP_MODULE_HDR,MVar2);
                if ((MVar2 != 0) && (iVar8 = COMMON_ISP_HdrPipeAllocateBuffer (pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,uVar3), iVar8 == -1))
                    uVar3 = uVar3 | 2;
                MVar2 = COMMON_ISP_IsBayer(ePixelFmtDomain,pIspChData);
                MVar2 = HalIspIsModuleDomainSupported(E_ISP_MODULE_WDR,MVar2);
                if ((MVar2 != 0) && (iVar8 = COMMON_ISP_WdrAllocateBuffer (pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,uVar3), iVar8 == -1))
                    uVar3 = uVar3 | 0x20;
                MVar2 = COMMON_ISP_IsBayer(ePixelFmtDomain,pIspChData);
                MVar2 = HalIspIsModuleDomainSupported(E_ISP_MODULE_STATS,MVar2);
                if ((MVar2 != 0) && (iVar8 = COMMON_ISP_StatsAllocateBuffer (pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,uVar3), iVar8 == -1))
                    uVar3 = uVar3 | 0x800;
                MVar2 = COMMON_ISP_IsBayer(ePixelFmtDomain,pIspChData);
                MVar2 = HalIspIsModuleDomainSupported(E_ISP_MODULE_MLOAD,MVar2);
                if ((MVar2 != 0) && (iVar8 = COMMON_ISP_MloadInit(pstCommonIspChnRes,pIspChData), iVar8 != 0))
                    uVar3 = uVar3 | 0x400;
                MVar2 = COMMON_ISP_IsBayer(ePixelFmtDomain,pIspChData);
                HalIspIsModuleDomainSupported(E_ISP_MODULE_LDC,MVar2);
                MVar2 = COMMON_ISP_IsBayer(ePixelFmtDomain,pIspChData);
                MVar2 = HalIspIsModuleDomainSupported(E_ISP_MODULE_CMDQ,MVar2);
                if ((MVar2 != 0) && (iVar8 = COMMON_ISP_CmdqAllocateBuffer (pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,uVar3), iVar8 == -1))
                    uVar3 = uVar3 | 0x2000;
                COMMON_ISP_InitChnFmt(pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,ePixelFmtDomain,eBayerId, eYuvOrder,uVar3);
                COMMON_ISP_InitIspAttr(pstCommonIspChnRes,pIspChData,u32InWidth,MVar10,ePixelFmtDomain,eBayerId, eYuvOrder,uVar3);
                COMMON_ISP_EnableChnInject3aProc(pIspChData->_uIspDevId,pIspChData->_uIspChnId, g_stCommonIspDev[pIspChData->_uIspDevId]._bIspInject3aProcs [pIspChData->_uIspChnId]);
                COMMON_ISP_EnableChnCus3A(pIspChData->_uIspDevId,pIspChData->_uIspChnId, g_stCommonIspDev[pIspChData->_uIspDevId]._uIspCus3aFlags[pIspChData->_uIspChnId]) ;
                uVar11 = IspLogGetEn();
                if ((uVar11 & 1) != 0)
                {
                    uVar11 = DRV_ISP_VifGetInputMask(g_stDrvIspHnd + pIspChData->_uIspDevId);
                    CamOsPrintf("\n===== [%s] begin ===== VifMask:%x, IspChn:%d PreOpen:%d\n", "COMMON_ISP_Open",uVar11,pIspChData->_uIspChnId,MVar6);
                }
                uVar11 = IspLogGetEn();
                if ((int)(uVar11 << 0x1f) < 0)
                    CamOsPrintf("Mode:%d, HdrType:%d, Ack:%d\n",pIspChData->_eIspRunMode, pIspChData->stHdrCfg.eHDRMode, (u32)pIspChData->_stIspCfgAttr.u8IspAckTie1Mask);
                uVar11 = IspLogGetEn();
                if ((int)(uVar11 << 0x1f) < 0)
                    CamOsPrintf("3DNR=%d, Rotation=%d, YuvDomain=%d\n",pIspChData->_uIsp3dnrLevel, pIspChData->_eIspRotationType,(u32)pIspChData->_stIspCfgAttr._bIsDomainYUV) ;
                uVar11 = IspLogGetEn();
                if ((uVar11 & 1) != 0)
                    CamOsPrintf("In(%d, %d), Crop(%d, %d), IQ(%d, %d)\n", (u32)pIspChData->_stIspCfgAttr.u16InWidth, (u32)pIspChData->_stIspCfgAttr.u16InHeight, pIspChData->_stIspCfgAttr.tCrop.w,pIspChData->_stIspCfgAttr.tCrop.h, (u32)pIspChData->_stIspCfgAttr.u16IQWidth, (u32)pIspChData->_stIspCfgAttr.u16IQHeight);
                uVar11 = IspLogGetEn();
                if ((int)(uVar11 << 0x1f) < 0)
                    CamOsPrintf("BayerID:%d, RgbIr:%d, DataPre:%d\n",pIspChData->_stIspCfgAttr.eSnrBayerID, pIspChData->_stIspCfgAttr.eSnrRgbIrId, pIspChData->_stIspCfgAttr.eIspDataPrecision);
                uVar11 = IspLogGetEn();
                if ((int)(uVar11 << 0x1f) < 0)
                    CamOsPrintf("CtrlFlag:0x%x, Cus3a:0x%x, InJect3a:%d, AllocFailFlag:0x%x\n", pIspChData->_uIspCtrlFlag,pIspChData->_uIspCus3aFlag, (u32)pIspChData->_bIspInject3aProc,uVar3);
                uVar3 = IspLogGetEn();
                if ((int)(uVar3 << 0x1f) < 0)
                    CamOsPrintf("CtrlNum : (Gain, Shutter) = (%d,%d)\r\n", pIspChData->_stIspSnrInfo.nAEGainCtrlNum, pIspChData->_stIspSnrInfo.nAEShutterCtrlNum);
                if (pIspChData->_bIspChnEn == 0)
                {
                    MVar2 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
                    uVar12 = 0;
                    if (MVar2 != 0)
                        uVar12 = pIspChData->_uIspSensorBindId;
                    uVar9 = pIspChData->_uIspDevId;
                    if (pIspChData->_pIsp3aCfgBufHnd == (ISP_CFG_BUF_HANDLE)0x0)
                    {
                        uVar3 = IspLogGetEn();
                        if ((int)(uVar3 << 0x1e) < 0)
                            CamOsPrintf("\n%s _pIsp3aCfgBufHnd is NULL!","COMMON_ISP_Open");
                        iVar8 = LIBCAMERA_CameraIspAlgoLoadIqFile(pIspChData->_uIspDevId,uVar12,&pIspChData->_pIsp3aCfgBufHnd);
                    }
                    else
                        iVar8 = 0;
                    if (g_stCommonIspDev[uVar9].stBufInfoIqBin[uVar12].pVirt != NULL)
                    {
                        uVar3 = IspLogGetEn();
                        if ((int)(uVar3 << 0x1c) < 0)
                            CamOsPrintf("\0014[%s] dev: %u, chn: %u release IqBufferInfo\n","COMMON_ISP_Open", pIspChData->_uIspDevId,uVar12);
                        CamOsMemUnmap(g_stCommonIspDev[uVar9].stBufInfoIqBin[uVar12].pVirt, g_stCommonIspDev[uVar9].stBufInfoIqBin[uVar12].nBufSize);
                        CamOsContiguousMemRelease(g_stCommonIspDev[uVar9].stBufInfoIqBin[uVar12].nPhysAddr);
                        CamOsMemset(g_stCommonIspDev[uVar9].stBufInfoIqBin + uVar12,0,0x28);
                    }
                    if (iVar8 == 0)
                    {
                        LIBCAMERA_CameraIspAlgo3aIqInit(pIspChData);
                    }
                    else
                    {
                        uVar12 = pIspChData->_uIspIqActIndex;
                        pIspChData->_uIspCtrlFlag = 0;
                        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.r_gain = 0x400;
                        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.gr_gain = 0x400;
                        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.gb_gain = 0x400;
                        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.wbg.b_gain = 0x400;
                        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.isp_gain_p0 = 0x400;
                        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.isp_gain_p1 = 0x400;
                        pIspChData->tIq[uVar12].tIqOutput.tIsp.Shd.isp_gain_post = 0x400;
                        pIspChData->tAe.tAeOutput.SensorGainHDR = 0xc00;
                        pIspChData->tAe.tAeOutput.Shutter = 5000;
                        pIspChData->tAe.tAeOutput.SensorGain = 0xc00;
                        *(u16 *)((int)&pIspChData->tAe.tAeOutput.HdrRatio + 2) = 0;
                        pIspChData->tAe.tAeOutput.ShutterHDR = 500;
                        *(u16 *)((int)&pIspChData->tAe.tAeOutput.HdrRatio1 + 2) = 0;
                        *(u16 *)&pIspChData->tAe.tAeOutput.HdrRatio = 0x4000;
                        *(u16 *)&pIspChData->tAe.tAeOutput.HdrRatio1 = 0x4000;
                        pIspChData->tAe.tAeOutput.IspGain = 0x400;
                        pIspChData->tAe.tAeOutput.IspGainHDR = 0x400;
                        pIspChData->tAwb.tAwbOutput.tGain.nRgain = 0x400;
                        pIspChData->tAwb.tAwbOutput.tGain.nGrgain = 0x400;
                        pIspChData->tAwb.tAwbOutput.tGain.nGbgain = 0x400;
                        pIspChData->tAwb.tAwbOutput.tGain.nBgain = 0x400;
                        uVar3 = IspLogGetEn();
                        if ((int)(uVar3 << 0x1e) < 0)
                            CamOsPrintf("\nLIBCAMERA_CameraIspAlgoLoadIqFile FAIL !!!!!! Line: %d",0x1d7b);
                    }
                }
                else
                {
                    MVar2 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
                    if ((MVar2 != 0) && (pIspChData->_bIspInject3aProc == 0))
                    {
                        MVar10 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
                        LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversion(MVar10,pIspChData);
                    }
                    DrvAlgo_IF_IQ_ForceTrigIQ(pIspChData->tIq[pIspChData->_uIspIqActIndex].hIq,IQ_PA_ALL,0);
                    COMMON_ISP_PROC_Cus3aReopenEvent(pIspChData);
                    *(u8 *) ((int)&g_stCommonIspSysInfo + ((pIspChData->eSync3aGroupId - E_CAMERA_GROUP_ID0) * 0x195 + pIspChData->_uIspDevId) * 4 + pIspChData->_uIspChnId + 0x31) = 0;
                }
                COMMON_ISP_IqSizeInit(pIspChData);
                COMMON_ISP_BindVifWdma2IspDevice(pIspChData->_uIspWdmaBindId,pIspChData->_uIspDevId);
                MVar2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                if (MVar2 != 0)
                {
                    u32VifChn = 0;
                    u8GroupID = 0;
                    u8PlaneID = 0;
                    g_mi_vif_internal_apis.DRV_VIF_GetDevIDByPipeID(pIspChData->_uIspWdmaBindId,&u32VifChn) ;
                    MVar5 = g_mi_vif_internal_apis.DRV_VIF_COMMON_ChnId2DevId(u32VifChn);
                    g_mi_vif_internal_apis.DRV_VIF_Dev2GroupId((MI_U32)MVar5,&u8GroupID);
                    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId ((u8)u8GroupID,(u8)MVar5,(u8 *)&pIspChData->_uIspSensorBindId,&u8PlaneID);
                    uVar3 = IspLogGetEn();
                    if ((int)(uVar3 << 0x1f) < 0)
                        CamOsPrintf("Frame mode update _uIspSensorBindId:0x%x\n",pIspChData->_uIspSensorBindId);
                }
                COMMON_ISP_RegisterCallbackAPI(pIspChData);
                g_stCommonIspDev[pIspChData->_uIspDevId]._uIspCurSerialCh = pIspChData->_uIspChnId;
                pIspChData->_bIspChnEn = 1;
                MVar2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                if (MVar2 == 0)
                {
                LAB_60036c00:
                    if (MVar6 == 0)
                        goto LAB_60036da0;
                }
                else
                {
                    COMMON_ISP_CmdqGetService(pIspChData->_uIspDevId);
                    MVar2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID) ;
                    if (MVar2 == 0)
                        goto LAB_60036c00;
                LAB_60036da0:
                    COMMON_ISP_CmdqReset(pIspChData->_uIspDevId,1);
                    COMMON_ISP_CmdqInit(pIspChData->_uIspDevId);
                    uVar12 = pIspChData->_uIspDevId;
                    MVar2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                    DRV_ISP_PowerOn(uVar12,g_stDrvIspHnd + uVar12,MVar2);
                }
                iVar8 = COMMON_ISP_FullConfig(pIspChData,E_ISP_STATE_INIT);
                if (iVar8 == -1)
                {
                    iVar8 = 0xff;
                }
                else
                    iVar8 = 0;
                MVar2 = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
                if ((MVar2 != 0) && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1f) < 0))
                {
                    uVar3 = DRV_ISP_VifGetInputMask(g_stDrvIspHnd + pIspChData->_uIspDevId);
                    uVar12 = DRV_ISP_GetIspInputMask(g_stDrvIspHnd + pIspChData->_uIspDevId,0);
                    uVar9 = DRV_ISP_GetIspInputMask(g_stDrvIspHnd + pIspChData->_uIspDevId,1);
                    CamOsPrintf("\n===== [%s] end ===== VifMask:%x, IspInputMask:(%x, %x)\n","COMMON_ISP_Open" ,uVar3,uVar12,uVar9);
                }
                if (iVar8 != 0)
                    goto LAB_600364d0;
                MVar2 = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR,pstCommonIspChnRes->stMhalIspInputCfg.eInput);
                iVar8 = 0;
                if (MVar2 != 0)
                {
                    COMMON_ISP_MaskIspInput(pIspChData->_uIspDevId,pIspChData,0,0,1);
                    iVar8 = 0;
                }
            }
            CamOsMutexUnlock(&g_stCommonIspDev[pstCommonIspChnRes->u32MhalDevId].stIspMutexLock);
            bVar1 = iVar8 == 0;
            goto LAB_60036446;
        }
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1e) < 0)
            CamOsPrintf("[%s] ISP device/chn ID(%d, %d) Error!\n","COMMON_ISP_Open", pstCommonIspChnRes->u32MhalDevId,pstCommonIspChnRes->u32MhalChnId);
    }
    bVar1 = 0;
LAB_60036446:
    return bVar1;
}

MS_S32 COMMON_ISP_PmResumeNotify(MI_U32 uIspDevId)
{
    MS_BOOL MVar1;
    u32 uVar2;
    MS_S32 MVar3;
    int iVar4;
    CommonIspChData_t *pIspChData;
    CommonIspChData_t **ppCVar5;

    if (uIspDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("#### [%s] start ####\n","COMMON_ISP_PmResumeNotify");
        COMMON_ISP_CmdqPreSwitchMode(0,NULL,E_ISP_CMDQ_IF_CB_RIU);
        iVar4 = 0;
        ppCVar5 = g_stCommonIspDev[0]._pIspChDatas;
        do
        {
            pIspChData = *ppCVar5;
            if ((pIspChData != NULL) && (pIspChData->_bIspChnEn != 0))
            {
                MVar1 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode,~E_MHAL_ISP_INPUT_MODE_INVALID);
                if (MVar1 != 0)
                    COMMON_ISP_MaskIspInput(pIspChData->_uIspDevId,pIspChData,0,0,1);
                COMMON_ISP_ProcFrameIQ(pIspChData,E_ISP_STATE_SET_AE);
            }
            iVar4 = iVar4 + 1;
            ppCVar5 = ppCVar5 + 1;
        } while (iVar4 != 4);
        g_stCommonIspDev[0].bIspSuspendStatus = 0;
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1f) < 0)
            CamOsPrintf("#### [%s] end ####\n","COMMON_ISP_PmResumeNotify");
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        MVar3 = 1;
    }
    else
    {
        uVar2 = IspLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n","COMMON_ISP_PmResumeNotify",uIspDevId);
        MVar3 = 0;
    }
    return MVar3;
}

