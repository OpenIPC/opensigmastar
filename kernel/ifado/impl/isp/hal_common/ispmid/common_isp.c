#include "cam_os_wrapper.h"
#include "../../../common/hal_common/mhal_common.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "../common_isp_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "../../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../../../interface/include/isp/mhal_vpe_isp.h"
#include "../../../../interface/include/isp/mi_isp_internal.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../mload_common.h"
#include "../ifado/hal_mload.h"
#include "../drv_mload.h"
#include "../ifado/hal_isp_af.h"
#include "../drv_ms_isp_general.h"
#include "../drv_ms_rwcfg.h"
#include "../ifado/ifado_reg_dsc_dec0.h"
#include "../ifado/ifado_reg_dsc_dec1.h"
#include "../ifado/ifado_reg_dsc_enc0.h"
#include "../ifado/ifado_reg_dsc_enc1.h"
#include "../ifado/ifado_reg_isp0.h"
#include "../ifado/ifado_reg_isp1.h"
#include "../ifado/ifado_reg_isp2.h"
#include "../ifado/ifado_reg_isp_af1.h"
#include "../ifado/ifado_reg_isp_af.h"
#include "../ifado/ifado_reg_isp_alsc.h"
#include "../ifado/ifado_reg_isp_ci.h"
#include "../ifado/ifado_reg_isp_ct_spk.h"
#include "../ifado/ifado_reg_isp_decomp.h"
#include "../ifado/ifado_reg_isp_dmag_fbc.h"
#include "../ifado/ifado_reg_isp_dmag_fbd.h"
#include "../ifado/ifado_reg_isp_dmagr.h"
#include "../ifado/ifado_reg_isp_dmagw.h"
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
#include "../ifado/ifado_reg_isp_gain0.h"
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
#include "../ifado/ifado_reg_isp_vif.h"
#include "../ifado/ifado_reg_isp_wdma420.h"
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
#include "../ifado/ifado_reg_isp_ldc.h"
#include "../ifado/ifado_reg_sgrdma.h"
#include "../ifado/ifado_reg_sgrgrp.h"
#include "../ifado/ifado_reg_sgwdma.h"
#include "../ifado/ifado_reg_sgwgrp.h"
#include "../ifado/hal_isp.h"
#include "../ifado/hal_isp_shadow.h"
#include "../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../libcamera_iq_struct.h"
#include "../ifado/iq_apiset.h"
#include "../isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "../../../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../../../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../../../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../../../interface/include/sensor/mi_sensor_internal.h"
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
#include "../../../../interface/include/vif/mi_vif_internal.h"
#include "../libcamera_private.h"
#include "../ifado/hal_isp_private.h"
#include "../ifado/hal_interrupt_handler.h"
#include "../../mi_isp_impl_datatype.h"
#include "../common_isp.h"
#include "../drv_isp_clk.h"
#include "../../../../interface/include/cus3a/isp_cus3a_if.h"
#include "../drv_isp_work_pool.h"
#include "../mdrv_mload.h"
#include "../../../sys/hal_common/hal_cmdq_internal.h"
#include "../drv_cam_autoexposure_simple.h"
#include "../drv_cam_autowhitebalance_simple.h"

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
int COMMON_ISP_EnableCus3A(u32 nDevId, uint nSerialCh, Cus3AEnable_t *pEn);
int COMMON_ISP_EnableChnInject3aProc(u32 nDevId, u32 nSerialCh, MS_BOOL bInject3aEn);
int COMMON_ISP_EnableInject3aProcs(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn);
int COMMON_ISP_Cus3aTriggerEvent(u32 nDevId, u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);
CameraPixelFmtDomain_e COMMON_ISP_MiPixelFormatToDomain(MI_SYS_PixelFormat_e eFmt, MI_SYS_DataPrecision_e eDataPrecision, MHalIspTopInputMode_e eInputMode, MS_U32 u32DmaFbcEn);
CameraBayerID_e COMMON_ISP_MiPixelFormatToBayerId(MI_SYS_PixelFormat_e eFmt);
CameraYuvOrder_e COMMON_ISP_MiPixelFormatToYuvOrder(MI_SYS_PixelFormat_e eFmt, MS_BOOL *pSwapYC, MS_BOOL *pSwapUV);
MS_U32 COMMON_ISP_MHalSensorBindIdToIspSensorBindId(MHalVpeSensorID_e eMHalSensorBindId);
void COMMON_ISP_3aIqCreate(CommonIspChData_t *pIspChData, IspAlgoInputHandle *pAlgoInputHandle);
void COMMON_ISP_InitChnSensor(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId);
int COMMON_ISP_InitChnFmt(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId, CameraYuvOrder_e eYuvOrder, MS_U32 u32AllocFailStatus, MS_BOOL bOthersOpened);
int COMMON_ISP_InitIspAttr(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId, CameraYuvOrder_e eYuvOrder, MS_U32 u32AllocFailStatus);
MS_BOOL COMMON_ISP_DumpDebugInfo(MI_U32 uDevId);
int COMMON_ISP_BindVifWdma2IspDevice(MS_U32 nVpeBindWdmaId, MS_U32 nIspDevId);
int COMMON_ISP_UnbindVifWdma2IspDevice(MS_U32 nVpeBindWdmaId);
int COMMON_ISP_GetIspDeviceMapByWdmaId(MS_U32 nVpeBindWdmaId, MS_U32 *pu32IspDevId);
void COMMON_ISP_ChnClose(CommonIspChData_t *pIspChData, IspCloseState_e eIspCloseState);
MS_BOOL COMMON_ISP_Create(struct MI_ISP_IMPL_ChnRes_s *pstCommonIspChnRes, struct MI_ISP_IMPL_SubChnRes_s *pstCommonIspSubChnRes, MI_ISP_ChannelAttr_t *pstChAttr);
MS_BOOL COMMON_ISP_Open(struct MI_ISP_IMPL_SubChnRes_s *pstCommonIspChnRes);
MS_BOOL COMMON_ISP_Close(MS_U32 uDevId, MS_U32 uChnId);
MS_BOOL COMMON_ISP_Reset(MS_U32 uDevId);
MS_S32 COMMON_ISP_PmPreSuspend(MI_U32 uIspDevId, MI_BOOL bEnWaitProcDone);
MS_S32 COMMON_ISP_PmExitSuspend(MI_U32 uIspDevId);
MS_S32 COMMON_ISP_PmSuspend(MI_U32 uIspDevId);
MS_S32 COMMON_ISP_PmResume(MI_U32 uIspDevId);
MS_S32 COMMON_ISP_PmResumeNotify(MI_U32 uIspDevId, MS_U32 bUnmask);

MS_S32 g_u32IspCmdqLoaclAvailableID[1];
int g_s32IspIsrNum[1];
IspMidSysInfo_t g_stCommonIspSysInfo;
static u32 g_u32IspBypassCus3A[1][32];
MS_U32 g_u32Wdma2IspDevIdMap[12];

MS_BOOL COMMON_ISP_MODULE_GetIrqNum(MI_U32 uIspDevId, MI_U32 *puIspIrqNum)
{
    MS_BOOL bVal;
    u32 u32Val;
    MI_U32 stU32;

    if (uIspDevId == 0)
    {
        stU32 = DRV_ISP_MODULE_GetIrqNum(0);
        *puIspIrqNum = stU32;
        bVal = 0x01;
    }
    else
    {
        u32Val = IspLogGetEn();
        bVal = (MS_BOOL)(u32Val & 2);
        if ((u32Val & 2) != 0)
        {
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, uIspDevId);
            bVal = 0;
        }
    }
    return bVal;
}

MS_BOOL CommonIspInit(MS_U32 uDevId)
{
    MS_BOOL bVal;
    HAL_ISP_HANDLE stHALISPHANDLE;
    u32 u32Val;
    IspPipeModule_e eIspModuleId;
    IspPipeModule_e stIspPipeModulee;

    stHALISPHANDLE = COMMON_ISP_GetHalHnd(uDevId);
    bVal = 0;
    if (stHALISPHANDLE != (HAL_ISP_HANDLE)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            stHALISPHANDLE = COMMON_ISP_GetHalHnd(uDevId);
            CamOsPrintf("[%d]===== [%s] ===== Hal=0x%x\n", uDevId, __FUNCTION__, stHALISPHANDLE);
        }
        g_stCommonIspDev[uDevId].bIspSuspendStatus = 0;
        DRV_ISP_CLK_EnableAll();
        HalIspInitHw(g_stDrvIspHnd[uDevId].hHalIspHnd);
        HalIspEnableInt(g_stDrvIspHnd[uDevId].hHalIspHnd);
        HalIspIrqClearCounter(uDevId);
        eIspModuleId = E_ISP_MODULE_MIRROR;
        do
        {
            stIspPipeModulee = eIspModuleId + E_ISP_MODULE_HDR;
            DRV_ISP_ModuleDown(g_stDrvIspHnd + uDevId, eIspModuleId, (void *)0);
            eIspModuleId = stIspPipeModulee;
        } while (stIspPipeModulee != E_ISP_MODULE_CMDQ);
        bVal = 0x01;
    }
    return bVal;
}

MS_BOOL CommonIspDeInit(MS_U32 uDevId)
{
    MS_BOOL bVal;
    IspPipeModule_e eIspModuleId;
    IspPipeModule_e stIspPipeModulee;

    if (uDevId == 0)
    {
        eIspModuleId = E_ISP_MODULE_MIRROR;
        do
        {
            stIspPipeModulee = eIspModuleId + E_ISP_MODULE_HDR;
            DRV_ISP_ModuleDown(g_stDrvIspHnd, eIspModuleId, (void *)0);
            eIspModuleId = stIspPipeModulee;
        } while (stIspPipeModulee != E_ISP_MODULE_CMDQ);
        DRV_ISP_CLK_DisableAll();
        bVal = 0x01;
    }
    else
    {
        bVal = 0;
    }
    return bVal;
}

MS_U16 COMMON_ISP_ReadRegWithBankAddr(u32 u32BankAddr)
{
    u32 u32Val;

    u32Val = LIBCAMERA_MODULE_IspGetRiuAddrBase();
    return *(MS_U16 *)((u32BankAddr & 0xffffff) * 2 + u32Val);
}








MS_BOOL COMMON_ISP_SensorBindExist(MS_U32 nSensorID)
{
    MS_BOOL bVal;
    MI_S32 stS32;

    if (nSensorID < 9)
    {
        stS32 = (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_Exist)(nSensorID);
        bVal = stS32 == 0;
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
    MS_BOOL bVal;

    bVal = COMMON_ISP_IsFrameMode(eMode, eInput);
    return bVal == 0;
}

MS_BOOL COMMON_ISP_IsEnableHdrPipe(CameraMode_e eMode)
{
    return 0;
}

MS_BOOL COMMON_ISP_IsRgbIrType(SEN_RGBIR eRgbIrId)
{
    return eRgbIrId < RGBIR_NONE;
}

MS_BOOL COMMON_ISP_IsYuv(CameraPixelFmtDomain_e ePixelFmtDomain, CommonIspChData_t *pIspChData)
{
    if (1 < (u32)(ePixelFmtDomain + ~eCameraPixelFmtDomain_Bayer16BPP))
    {
        if (pIspChData == (CommonIspChData_t *)0)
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
    MS_BOOL bVal;

    bVal = COMMON_ISP_IsYuv(ePixelFmtDomain, pIspChData);
    return bVal == 0;
}

MS_BOOL COMMON_ISP_IsGamma16to12(CameraMode_e eMode, CameraHdrType_e eHdrType, CameraPixelFmtDomain_e ePixelFmtDomain)
{
    return ePixelFmtDomain == eCameraPixelFmtDomain_Bayer16BPP;
}

MS_BOOL COMMON_ISP_IsRotMode(IspRotationType_e eRotType)
{
    if (eIspRotationType_270_Mirror < eRotType)
    {
        return 0;
    }
    return (1 << (eRotType & 0xff) & 0xcaU) != 0;
}

u8 COMMON_ISP_IsBypassSensorSetting(CommonIspChData_t *pIspChData)
{
    return pIspChData->_bIspInject3aProc != 0;
}

MS_U32 COMMON_ISP_GetVifChBySensorId(unsigned int nSensorId)
{
    MS_BOOL bVal;
    int s32Val;
    u32 u32Val;
    char *szFmt;
    MI_S32 stS32;
    u32 u32Val2;

    bVal = COMMON_ISP_SensorBindExist(nSensorId);
    if (bVal != 0)
    {
        u32Val2 = (u32)(u8)u32Val2;
        s32Val = (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_SnrPad2GroupId)((u8)nSensorId, (u8 *)((int)&u32Val2 + 1), (u8 *)0);
        if (s32Val == -1)
        {
            u32Val = IspLogGetEn();
            if (!(u32Val & 2))
            {
                return -1;
            }
            u32Val = u32Val2 >> 8 & 0xff;
            szFmt = "[%s] Invalid group ID, Sensor ID = 0x%x, nGroupID = 0x%x\n";
        }
        else
        {
            stS32 = (*g_mi_vif_internal_apis.DRV_VIF_Group2DevId)(ISP_PART(u32Val2, u8, 1), (MI_U8 *)((int)&u32Val2 + 2));
            if (stS32 == -1)
            {
                u32Val = IspLogGetEn();
                if (!(u32Val & 2))
                {
                    return -1;
                }
                u32Val = u32Val2 >> 0x10 & 0xff;
                nSensorId = u32Val2 >> 8 & 0xff;
                szFmt = "[%s] Invalid Device ID, nGroupID = 0x%x, nDevID = 0x%x\n";
            }
            else
            {
                stS32 = (*g_mi_vif_internal_apis.DRV_VIF_Dev2ChnId)(ISP_PART(u32Val2, u8, 2), (MI_U8 *)((int)&u32Val2 + 3));
                if (stS32 != -1)
                {
                    return u32Val2 >> 0x18;
                }
                u32Val = IspLogGetEn();
                if (!(u32Val & 2))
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
    u32 u32Val;
    MS_U32 stMSU32;

    if (pIspChData == (CommonIspChData_t *)0)
    {
        u32Val = -1;
    }
    else
    {
        u32Val = pIspChData->_uIspWdmaBindId;
        if (u32Val == -1)
        {
            stMSU32 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
            return stMSU32;
        }
    }
    return u32Val;
}

MS_U32 COMMON_ISP_SelectIspPipeSource(CommonIspChData_t *pIspChData)
{
    MS_U32 stMSU32;

    if ((pIspChData == (CommonIspChData_t *)0) ||
        (stMSU32 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId), stMSU32 == -1))
    {
        stMSU32 = 0;
    }
    else
    {
        (*g_mi_vif_internal_apis.DRV_VIF_SwitchRealtimeVifCh)(pIspChData->_uIspDevId,
                                                              *(void **)((int)g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd + 0x1b0), 0, stMSU32);
        stMSU32 = 1;
    }
    return stMSU32;
}



CommonIspChData_t *COMMON_ISP_GetProcChData(CommonIspChData_t *pIspChData, MS_BOOL bNextChn)
{
    u32 u32Val;
    CommonIspChData_t *pVal;
    int s32Val;
    u32 u32Val2;
    u32 u32Val3;

    u32Val = 0;
    u32Val2 = 0;
    if (pIspChData != (CommonIspChData_t *)0)
    {
        u32Val = pIspChData->_uIspDevId;
        u32Val2 = pIspChData->_uIspChnId;
    }
    s32Val = 0x20;
    do
    {
        if (bNextChn == 0)
        {
            u32Val3 = u32Val2 + 0x1f;
        }
        else
        {
            u32Val3 = u32Val2 + 1;
        }
        u32Val2 = u32Val3 & 0x1f;
        pVal = g_stCommonIspDev[u32Val]._pIspChDatas[u32Val2];
    } while (((pVal == (CommonIspChData_t *)0) || (pVal->_bIspChnEn == 0)) &&
             (s32Val = s32Val + -1, s32Val != 0));
    return pVal;
}

MS_U64 COMMON_ISP_GetSensorFrmCnt(CommonIspChData_t *pIspChData)
{
    MS_U32 stMSU32;
    MI_U64 stU64;

    stMSU32 = COMMON_ISP_GetMappingVifCh(pIspChData);
    if (stMSU32 != -1)
    {
        stMSU32 = COMMON_ISP_GetMappingVifCh(pIspChData);
        stU64 = (*g_mi_vif_internal_apis.DRV_VIF_GetSensorFrmCnt64)(stMSU32);
        return stU64;
    }
    return 0;
}



void COMMON_ISP_SetSensorAeNotify(u32 nVifCh, CommonIspChData_t *pIspChData)
{
    (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_AeNotify)(nVifCh, E_SENSOR_FRAME_ACTIVE);
    return;
}

MS_U32 COMMON_ISP_ChnOpenedNum(MS_U32 uDevId)
{
    MS_U32 stMSU32;
    int s32Val;
    CommonIspChData_t **pVal;

    s32Val = 0;
    stMSU32 = 0;
    pVal = g_stCommonIspDev[uDevId]._pIspChDatas;
    do
    {
        if ((*pVal != (CommonIspChData_t *)0) && ((*pVal)->_bIspChnEn != 0))
        {
            stMSU32++;
        }
        s32Val++;
        pVal++;
    } while (s32Val != 0x20);
    return stMSU32;
}

int COMMON_ISP_RegisterCallbackAPI(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    void *pData;

    pData = (void *)pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd((MS_U32)pData);
    if ((stDRVISPHANDLE == (DRV_ISP_HANDLE)0) ||
        (s32Val = DRV_ISP_RegisterCallback(g_stDrvIspHnd + (int)pData, E_ISP_CB_TYPE_FRAME_DONE,
                                           COMMON_ISP_PROC_FrameDoneProc, pData),
         s32Val != 0))
    {
        s32Val = -1;
    }
    else
    {
        s32Val = DRV_ISP_RegisterCallback(g_stDrvIspHnd + (int)pIspChData->_uIspDevId, E_ISP_CB_TYPE_FRAME_START,
                                          COMMON_ISP_PROC_FrameStartProc, (void *)pIspChData->_uIspDevId);
        s32Val = -(u32)(s32Val != 0);
    }
    return s32Val;
}

int COMMON_ISP_UnRegisterCallbackAPI(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    DrvIspCbType_e eID;
    DrvIspCbType_e stDrvIspCbTypee;

    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (stDRVISPHANDLE == (DRV_ISP_HANDLE)0)
    {
        s32Val = -1;
    }
    else
    {
        eID = E_ISP_CB_TYPE_FRAME_DONE;
        do
        {
            stDrvIspCbTypee = eID + E_ISP_CB_TYPE_FRAME_START;
            DRV_ISP_RegisterCallback(g_stDrvIspHnd + pIspChData->_uIspDevId, eID, (DrvIspCallback)0, (void *)0);
            eID = stDrvIspCbTypee;
        } while (stDrvIspCbTypee != E_ISP_CB_TYPE_MAX);
        s32Val = 0;
    }
    return s32Val;
}

CommonIspIrqStatus_e CommonIspCheckIrq(MI_U32 uIspDevId, CommonIspIrqMode_e eIspIrqMode)
{
    u32 u32Val;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    CommonIspIrqStatus_e stCommonIspIrqStatuses[2];

    stCommonIspIrqStatuses[0] = E_COMMON_ISP_IRQ_NONE;
    if (uIspDevId == 0)
    {
        stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(0);
        if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
        {
            s32Val = DRV_ISP_ISR_Isr(0, g_stDrvIspHnd, eIspIrqMode, (IspIrqStatus_e *)stCommonIspIrqStatuses);
            if (s32Val == 0)
            {
                return stCommonIspIrqStatuses[0];
            }
            u32Val = IspLogGetEn();
            if (u32Val & 2)
            {
                CamOsPrintf("[%s] ISP device ID(%d) Line: %d Error!\n", __FUNCTION__, 0, 0x492);
                return E_COMMON_ISP_IRQ_NONE;
            }
        }
    }
    else
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, uIspDevId);
    }
    return E_COMMON_ISP_IRQ_NONE;
}

void COMMON_ISP_CmdqReleaseService(u32 nDevId)
{
    HAL_CMDQ_internal_apis_t *pVal;

    if (g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd != (MHAL_CMDQ_CmdqInterface_t *)0)
    {
        pVal = HAL_CMDQ_GetInternalApis();
        (*pVal->mhal_cmdq_ReleaseSysCmdqService)(g_u32IspCmdqLoaclAvailableID[nDevId]);
        g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd = (MHAL_CMDQ_CmdqInterface_t *)0;
    }
    if (g_u32IspCmdqLoaclAvailableID[nDevId] != -1)
    {
        pVal = HAL_CMDQ_GetInternalApis();
        (*pVal->mhal_cmdq_ReleaseId)(g_u32IspCmdqLoaclAvailableID[nDevId]);
        g_u32IspCmdqLoaclAvailableID[nDevId] = -1;
    }
    return;
}

int COMMON_ISP_CmdqGetService(u32 nDevId)
{
    HAL_CMDQ_internal_apis_t *pVal;
    MS_S32 stMSS32;
    u32 u32Val;
    int s32Val;
    MHAL_CMDQ_CmdqInterface_t *pVal2;
    MHAL_CMDQ_BufDescript_t stMHALCMDQBufDescript;

    if (g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd == (MHAL_CMDQ_CmdqInterface_t *)0)
    {
        stMHALCMDQBufDescript.u32CmdqBufSize = nDevId;
        CamOsMemset(&stMHALCMDQBufDescript, 0, 8);
        stMHALCMDQBufDescript.u32CmdqBufSizeAlign = 0x20;
        stMHALCMDQBufDescript.u32CmdqBufSize = HalIspGetCmdqBuffSizePerFrame();
        stMHALCMDQBufDescript.u32CmdqBufSize = stMHALCMDQBufDescript.u32CmdqBufSize << 2;
        pVal = HAL_CMDQ_GetInternalApis();
        stMSS32 = (*pVal->mhal_cmdq_GetFreeId)();
        g_u32IspCmdqLoaclAvailableID[nDevId] = stMSS32;
        if (stMSS32 < 0)
        {
            ISPMID_ERR("[%s] Can\'t Get ISP CmdQ Free ID!!\n", __FUNCTION__);
        }
        else
        {
            pVal = HAL_CMDQ_GetInternalApis();
            pVal2 = (*pVal->mhal_cmdq_GetSysCmdqService)(g_u32IspCmdqLoaclAvailableID[nDevId], &stMHALCMDQBufDescript, 0);
            g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd = pVal2;
            if (pVal2 != (MHAL_CMDQ_CmdqInterface_t *)0)
            {
                u32Val = IspLogGetEn();
                if ((u32Val & 1) == 0)
                {
                    return 0;
                }
                CamOsPrintf("[Dev %d]CmdQ Free ID = %d, IspLocalCmdQHnd = 0x%x\n", nDevId,
                            g_u32IspCmdqLoaclAvailableID[nDevId],
                            g_stCommonIspDev[nDevId]._pstIspLocalCmdqHnd);
                goto next;
            }
            COMMON_ISP_CmdqReleaseService(nDevId);
            ISPMID_ERR("[%s] Error, Can\'t get CmdQ Service!! CmdQ ID = %d\n", __FUNCTION__, g_u32IspCmdqLoaclAvailableID[nDevId]);
        }
        s32Val = -1;
    }
    else
    {
    next:
        s32Val = 0;
    }
    return s32Val;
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
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;

    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDRVISPHANDLE == (DRV_ISP_HANDLE)0)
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
    MS_S32 stMSS32;
    MHAL_CMDQ_CmdqInterface_t *pVal;

    pVal = g_stCommonIspDev[uDevId]._pstIspLocalCmdqHnd;
    if (bResetIsp != 0)
    {
        HalIspIrqResetIp(g_stDrvIspHnd[uDevId].hHalIspHnd, 1);
    }
    if (pVal != (MHAL_CMDQ_CmdqInterface_t *)0)
    {
        (*pVal->MHAL_CMDQ_ClearTriggerEvent)(pVal);
        (*pVal->MHAL_CMDQ_CmdqAbortBuffer)(pVal);
        stMSS32 = (*pVal->MHAL_CMDQ_CmdqResetEngine)(pVal);
        if (stMSS32 != 0)
        {
            ISPMID_ERR("[%s] Reset Cmdq Fail\n", __FUNCTION__);
        }
        (*pVal->MHAL_CMDQ_ClearTriggerEvent)(pVal);
    }
    return 0;
}















int COMMON_ISP_CmdqBuffGet(MS_U32 uDevId)
{
    void *src;
    void *dest;
    int s32Val;
    BufHandle stBufHandle;
    u32 u32Val;
    u32 u32Val2;

    u32Val2 = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex;
    stBufHandle = g_stCommonIspDev[uDevId].hIspCmdqBufWorkingHnd[u32Val2];
    u32Val = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[u32Val2];
    if (g_stCommonIspDev[uDevId].hIspCmdqBufPoolHnd == (BufPoolHandle)0)
    {
        ISPMID_DBG("[%s] hIspCmdqBufPoolHnd == NULL\n", __FUNCTION__);
        return -1;
    }
    if (u32Val == 0)
    {
        src = (void *)0;
    }
    else
    {
        if (stBufHandle == (BufHandle)0)
        {
            u32Val = 0;
            src = (void *)0;
        }
        else
        {
            src = BufGetVirtAddr(stBufHandle);
            if (src == (void *)0)
            {
                u32Val = 0;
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
        u32Val = 0;
    }
    else
    {
        dest = BufGetVirtAddr(stBufHandle);
        if (src != (void *)0)
        {
            s32Val = 0;
            if (dest == (void *)0)
                goto next;
            CamOsMemcpy(dest, src, u32Val << 3);
        }
        s32Val = 0;
    }
next:
    g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex = u32Val2;
    g_stCommonIspDev[uDevId].hIspCmdqBufWorkingHnd[u32Val2] = stBufHandle;
    g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[u32Val2] = u32Val;
    return s32Val;
}

int COMMON_ISP_CmdqBuffKick(MS_U32 uDevId)
{
    MHAL_CMDQ_MultiCmdBufMask_t *pVal;
    MHAL_CMDQ_CmdqInterface_t *pVal2;
    u32 u32Val;
    u32 u32Val2;

    u32Val2 = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingHndIndex;
    pVal2 = g_stCommonIspDev[uDevId]._pstIspCurCmdqHnd;
    u32Val = g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[u32Val2];
    if ((pVal2 != (MHAL_CMDQ_CmdqInterface_t *)0) && (u32Val != 0))
    {
        pVal = BufGetVirtAddr(g_stCommonIspDev[uDevId].hIspCmdqBufWorkingHnd[u32Val2]);
        (*pVal2->MHAL_CMDQ_WriteRegCmdqMaskMulti)(pVal2, pVal, (MS_U16)u32Val);
    }
    g_stCommonIspDev[uDevId].u32IspCmdqBufWorkingWriteIndex[u32Val2] = 0;
    if (g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum < u32Val)
    {
        g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum = u32Val;
    }
    else
    {
        g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum =
            g_stCommonIspDev[uDevId].u32IspDbgCmdqBufRegWriteMaxNum;
    }
    if ((pVal2 != (MHAL_CMDQ_CmdqInterface_t *)0) &&
        (g_stCommonIspDev[uDevId]._pstIspLocalCmdqHnd == pVal2))
    {
        (*pVal2->MHAL_CMDQ_KickOffCmdq)(pVal2);
    }
    return 0;
}

void COMMON_ISP_CmdqChangeIfCb(MS_U32 uDevId, CommonIspCmdqIfCb_e eIspCmdqIfCb)
{
    HAL_ISP_HANDLE stHALISPHANDLE;
    IspCmdqIf_t *pNew;
    void *pVal;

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
        pVal = LIBCAMERA_CmdqDelay;
    }
    else
    {
        if (eIspCmdqIfCb != E_ISP_CMDQ_IF_CB_BUF)
        {
            CamOsMemset(pNew, 0, 0x14);
            pNew = (IspCmdqIf_t *)0;
            goto next;
        }
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegW = LIBCAMERA_CmdqBufModeRegW;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegWM = LIBCAMERA_CmdqBufModeRegWM;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegWMaskMulti = LIBCAMERA_CmdqBufModeRegWMaskMulti;
        pVal = NULL;
        g_stCommonIspDev[uDevId].stIspRegCmdqIf.RegPollWait =
            NULL;
    }
    g_stCommonIspDev[uDevId].stIspRegCmdqIf.CmdDelay = pVal;
next:
    HalIspChangeRegCmdqIf(g_stDrvIspHnd[uDevId].hHalIspHnd, pNew);
    return;
}

void COMMON_ISP_CmdqPreSwitchMode(MS_U32 uDevId, MHAL_CMDQ_CmdqInterface_t *pstNewCmdqHnd, CommonIspCmdqIfCb_e eIspCmdqIfCb)
{
    int s32Val;

    if (pstNewCmdqHnd == (MHAL_CMDQ_CmdqInterface_t *)0)
    {
        eIspCmdqIfCb = E_ISP_CMDQ_IF_CB_RIU;
    }
    else if (eIspCmdqIfCb == E_ISP_CMDQ_IF_CB_BUF)
    {
        s32Val = COMMON_ISP_CmdqBuffGet(uDevId);
        if (s32Val == -1)
        {
            ISPMID_ERR("[%s] B2C\n", __FUNCTION__);
            eIspCmdqIfCb = E_ISP_CMDQ_IF_CB_CMDQ;
        }
    }
    else if (eIspCmdqIfCb == E_ISP_CMDQ_IF_CB_RIU)
    {
        pstNewCmdqHnd = (MHAL_CMDQ_CmdqInterface_t *)0;
    }
    g_stCommonIspDev[uDevId]._pstIspCurCmdqHnd = pstNewCmdqHnd;
    COMMON_ISP_CmdqChangeIfCb(uDevId, eIspCmdqIfCb);
    return;
}

void COMMON_ISP_CmdqAddWaitEvent(MS_U32 uIspDevId, IspCmdqIrqEvent_e eIrqEvent, MS_BOOL bIsClrBeforeAdd, MS_BOOL bIsRealtimeMode)
{
    HAL_ISP_HANDLE stHALISPHANDLE;
    MHAL_CMDQ_EventId_e stMHALCMDQEventIde;
    DRV_ISP_HANDLE handle;
    int s32Val;
    int s32Val2;
    u32 u32Event;

    if (g_stCommonIspDev[uIspDevId]._pstIspCurCmdqHnd != (MHAL_CMDQ_CmdqInterface_t *)0)
    {
        stHALISPHANDLE = COMMON_ISP_GetHalHnd(uIspDevId);
        stMHALCMDQEventIde = HalIspGetIspCmdqTrigBusId(uIspDevId, stHALISPHANDLE, eIrqEvent);
        if (stMHALCMDQEventIde == -1)
        {
            stMHALCMDQEventIde = E_MHAL_CMDQEVE_ISP_TRIG;
        }
        handle = COMMON_ISP_GetDrvHnd(uIspDevId);
        if (bIsClrBeforeAdd != 0)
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
            s32Val = HalIspGetIspCmdqTrigBusId(uIspDevId, stHALISPHANDLE, 1);
            stHALISPHANDLE = COMMON_ISP_GetHalHnd(uIspDevId);
            s32Val2 = HalIspGetIspCmdqTrigBusId(uIspDevId, stHALISPHANDLE, 4);
            if (s32Val == s32Val2)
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
    return;
}

void COMMON_ISP_MaskIspInput(MS_U32 uDevId, CommonIspChData_t *pIspChData, MS_U32 uIspPipe, MS_BOOL bMaskEn, MS_BOOL bShadowEn)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;

    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
    {
        if ((uIspPipe == 1) || (uIspPipe == -1))
        {
            DRV_ISP_SetIspInputMask(g_stDrvIspHnd + uDevId, 1, (u32)bMaskEn, (u32)bShadowEn, 0);
        }
        if (0xfffffffd < uIspPipe - 1)
        {
            DRV_ISP_SetIspInputMask(g_stDrvIspHnd + uDevId, 0, (u32)bMaskEn, (u32)bShadowEn, 0);
            return;
        }
    }
    return;
}





int COMMON_ISP_AllocDmaBuffer(MS_U32 uDevId, void *ptMemAlloc, char *pName, MS_U32 nReqSize, ss_phys_addr_t *pPhysAddr, void **pVirtAddr, ss_miu_addr_t *pMiuAddr, MS_BOOL bCache)
{
    u32 u32Val;
    s32 sts32;
    void *pVal;
    ss_phys_addr_t stssphysaddr;
    u64 u64Val;

    u64Val = 0;
    if (uDevId == 0)
    {
        sts32 = (*g_stCommonIspDev[0]._stIspMemAlloc.alloc)(0, (u8 *)pName, nReqSize, (u64 *)&u64Val);
        if (sts32 == 0)
        {
            pVal = (*g_stCommonIspDev[0]._stIspMemAlloc.map)(u64Val, nReqSize, bCache);
            *pVirtAddr = pVal;
            if (pVal != (void *)0)
            {
                stssphysaddr = u64Val;
                *(u64 *)pMiuAddr = u64Val;
                if (ptMemAlloc == (void *)0)
                {
                    stssphysaddr = CamOsMemMiuToPhys(u64Val);
                }
                *pPhysAddr = stssphysaddr;
                u32Val = IspLogGetEn();
                if (!(u32Val & 1))
                {
                    return 0;
                }
                CamOsPrintf("[%s][0x%x][%s]Sz=0x%x , Miu=0x%llx, Virt=0x%x\n", __FUNCTION__, ptMemAlloc, pName, nReqSize, u64Val, *pVirtAddr);
                return 0;
            }
            (*g_stCommonIspDev[0]._stIspMemAlloc.free)(0, u64Val);
            ISPMID_ERR("[%s][0x%x] Alloc [%s] fail to map Virt=0 from Miu=0x%llx", __FUNCTION__, ptMemAlloc, pName, u64Val);
        }
        else
        {
            ISPMID_ERR("[%s][0x%x] Failed to allocate physical memory, req size = 0x%X, err code = 0x%X\n", __FUNCTION__, ptMemAlloc, nReqSize, sts32);
        }
    }
    else
    {
        ISPMID_ERR("[%s] uDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, uDevId, 1);
    }
    return -1;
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
    ss_miu_addr_t *pVal;
    ss_miu_addr_t nMiuAddr;
    ss_miu_addr_t stssmiuaddr;
    int s32Val;
    u32 u32Val;

    u32Val = pIspChData->_uIspDevId;
    if (g_stCommonIspDev[u32Val].hIspCmdqBufPoolHnd != (void *)0)
    {
        BufPoolRelease(g_stCommonIspDev[u32Val].hIspCmdqBufPoolHnd);
    }
    pVal = &g_stCommonIspDev[u32Val].stIspCmdqBufPoolInfo.nMiuAddr;
    stssmiuaddr = *pVal;
    s32Val = *(int *)((int)&g_stCommonIspDev[u32Val].stIspCmdqBufPoolInfo.nMiuAddr + 4);
    nMiuAddr = *pVal;
    g_stCommonIspDev[u32Val].hIspCmdqBufPoolHnd = (BufPoolHandle)0;
    g_stCommonIspDev[u32Val].u32IspCmdqBufPoolUnitSize = 0;
    if ((int)stssmiuaddr != 0 || s32Val != 0)
    {
        COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, nMiuAddr, g_stCommonIspDev[u32Val].stIspCmdqBufPoolInfo.pVirt,
                                 g_stCommonIspDev[u32Val].stIspCmdqBufPoolInfo.nBufSize);
    }
    CamOsMemset(&g_stCommonIspDev[u32Val].stIspCmdqBufPoolInfo, 0, 0x28);
    CamOsPrintf(KERN_DEBUG "[%s]:%d \n", __FUNCTION__, 0x6c9);
    return 0;
}

int COMMON_ISP_CmdqAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    u32 u32Val;
    u32 u32Val2;
    BufPoolHandle stBufPoolHandle;
    MI_U32 stU32;
    MS_U32 nReqSize;
    int s32Val;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    void *pVal;
    u64 u64Val;
    u64 u64Val2;
    char cVals[10];

    u64Val = 0;
    u64Val2 = 0;
    stU32 = pstCommonIspChnRes->u32MhalDevId;
    pVal = (void *)0;
    memcpy(cVals, "ISP0_CMDQ", 10);
    if ((g_stCommonIspDev[stU32].stIspCmdqBufPoolInfo.nMiuAddr == 0) &&
        (g_stCommonIspDev[stU32].hIspCmdqBufPoolHnd == (BufPoolHandle)0))
    {
        ptMemAlloc = (MHalIspAllocPhyMem_t *)0;
        if (((pstCommonIspChnRes->stMhalIspAlloc).alloc !=
             NULL) &&
            ((pstCommonIspChnRes->stMhalIspAlloc).free != NULL))
        {
            ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
        }
        u32Val = HalIspGetCmdqBuffSizePerFrame();
        nReqSize = u32Val << 1;
        g_stCommonIspDev[stU32].u32IspCmdqBufPoolUnitSize = u32Val;
        if (nReqSize != 0)
        {
            s32Val = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId, ptMemAlloc, cVals, nReqSize,
                                               (ss_phys_addr_t *)&u64Val, &pVal, (ss_miu_addr_t *)&u64Val2, 0x01);
            if (s32Val == -1)
            {
                COMMON_ISP_CmdqReleaseBuffer(pIspChData);
                u32Val2 = IspLogGetEn();
                s32Val = -1;
                if (u32Val2 & 2)
                {
                    CamOsPrintf("Failed to allocate Cmdq-Buffer physical memory, req size = 0x%X\n",
                                nReqSize);
                }
                goto next;
            }
            CamOsMemset(pVal, 0, nReqSize);
            g_stCommonIspDev[stU32].stIspCmdqBufPoolInfo.nMiuAddr = u64Val2;
            g_stCommonIspDev[stU32].stIspCmdqBufPoolInfo.nWidth = u32InWidth;
            g_stCommonIspDev[stU32].stIspCmdqBufPoolInfo.nHeight = u32InHeight;
            g_stCommonIspDev[stU32].stIspCmdqBufPoolInfo.pVirt = pVal;
            g_stCommonIspDev[stU32].stIspCmdqBufPoolInfo.nPhysAddr = u64Val;
            g_stCommonIspDev[stU32].stIspCmdqBufPoolInfo.nBufSize = nReqSize;
            g_stCommonIspDev[stU32].stIspCmdqBufPoolInfo.nPitch = 0;
            stBufPoolHandle = BufPoolInit(2, g_stCommonIspDev[stU32].u32IspCmdqBufPoolUnitSize,
                                          u64Val, pVal, u64Val2);
            g_stCommonIspDev[stU32].hIspCmdqBufPoolHnd = stBufPoolHandle;
            if (stBufPoolHandle == (BufPoolHandle)0)
            {
                s32Val = -1;
                COMMON_ISP_CmdqReleaseBuffer(pIspChData);
                goto next;
            }
        }
    }
    s32Val = 0;
next:
    return s32Val;
}


int COMMON_ISP_3dnrReleaseBuffer(CommonIspChData_t *pIspChData, MS_BOOL bIs3Dnr, MS_BOOL bIsRot)
{
    ss_miu_addr_t *pVal;

    if (bIs3Dnr != 0)
    {
        pVal = &(pIspChData->stIsp3dnrHistBufPoolInfo).nMiuAddr;
        if ((int)*pVal != 0 ||
            *(int *)((int)&(pIspChData->stIsp3dnrHistBufPoolInfo).nMiuAddr + 4) != 0)
        {
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pVal, (pIspChData->stIsp3dnrHistBufPoolInfo).pVirt,
                                     (pIspChData->stIsp3dnrHistBufPoolInfo).nBufSize);
        }
        CamOsMemset(&pIspChData->stIsp3dnrHistBufPoolInfo, 0, 0x28);
        pVal = &(pIspChData->stIsp3dnrRefBufPoolInfo).nMiuAddr;
        if ((int)*pVal != 0 || *(int *)((int)&(pIspChData->stIsp3dnrRefBufPoolInfo).nMiuAddr + 4) != 0)
        {
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pVal, (pIspChData->stIsp3dnrRefBufPoolInfo).pVirt,
                                     (pIspChData->stIsp3dnrRefBufPoolInfo).nBufSize);
        }
        CamOsMemset(&pIspChData->stIsp3dnrRefBufPoolInfo, 0, 0x28);
        CamOsMemset(&pIspChData->_stIspDnrCfgAttr, 0, 0x58);
        pVal = &(pIspChData->stIsp3dnrMotBufPoolInfo).nMiuAddr;
        if ((int)*pVal != 0 || *(int *)((int)&(pIspChData->stIsp3dnrMotBufPoolInfo).nMiuAddr + 4) != 0)
        {
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pVal, (pIspChData->stIsp3dnrMotBufPoolInfo).pVirt,
                                     (pIspChData->stIsp3dnrMotBufPoolInfo).nBufSize);
        }
        CamOsMemset(&pIspChData->stIsp3dnrMotBufPoolInfo, 0, 0x28);
        CamOsMemset(&pIspChData->_stIspMotCfgAttr, 0, 0x58);
    }
    if (bIsRot != 0)
    {
        if (*(int *)((int)&(pIspChData->stIspRotBufPoolInfo).nMiuAddr + 4) != 0 ||
            (int)(pIspChData->stIspRotBufPoolInfo).nMiuAddr != 0)
        {
            DRV_ISP_RotReleaseBufSize(&pIspChData->_stIspRotCfgParam);
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, (pIspChData->stIspRotBufPoolInfo).nMiuAddr,
                                     (pIspChData->stIspRotBufPoolInfo).pVirt, (pIspChData->stIspRotBufPoolInfo).nBufSize);
        }
        CamOsMemset(&pIspChData->stIspRotBufPoolInfo, 0, 0x28);
        CamOsMemset(&pIspChData->_stIspRotCfgAttr, 0, 0x38);
        CamOsMemset(&pIspChData->_stIspRotCfgParam, 0, 0x58);
    }
    return 0;
}

int COMMON_ISP_RotAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    MS_BOOL bVal;
    u8 u8Val;
    u32 u32Val;
    u32 nReqSize;
    int s32Val;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    void *pVal;
    u64 u64Val;
    u64 u64Val2;
    IspRotParam_t stIspRotParam;
    char cVals[10];

    u64Val = 0;
    u64Val2 = 0;
    pVal = (void *)0;
    memcpy(cVals, "ISP0_TURN", 10);
    memset(&stIspRotParam, 0, 0x58);
    if (*(int *)((int)&(pIspChData->stIspRotBufPoolInfo).nMiuAddr + 4) == 0 &&
        (int)(pIspChData->stIspRotBufPoolInfo).nMiuAddr == 0)
    {
        ptMemAlloc = (MHalIspAllocPhyMem_t *)0;
        if (((pstCommonIspChnRes->stMhalIspAlloc).alloc !=
             NULL) &&
            (ptMemAlloc = (MHalIspAllocPhyMem_t *)0,
             (pstCommonIspChnRes->stMhalIspAlloc).free != NULL))
        {
            ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
        }
        bVal = HalIspIsModuleAfterRot(E_ISP_MODULE_ROT);
        if (bVal == 0)
        {
            ISPMID_DBG("[%s] rot=%d\n", __FUNCTION__, (pstCommonIspChnRes->stMhalIspRotCfg).enRotType);
            bVal = HalIspIsRotEngineType((pstCommonIspChnRes->stMhalIspRotCfg).enRotType);
            if ((bVal != 0) &&
                (*(int *)((int)&(pIspChData->stIspRotBufPoolInfo).nMiuAddr + 4) == 0 &&
                 (int)(pIspChData->stIspRotBufPoolInfo).nMiuAddr == 0))
            {
                CamOsMemset(&stIspRotParam, 0, 0x58);
                stIspRotParam.eRotType = (pstCommonIspChnRes->stMhalIspRotCfg).enRotType;
                stIspRotParam.u16FrameWidth = (u16)u32InWidth;
                stIspRotParam.u16FrameHeight = (u16)u32InHeight;
                stIspRotParam.u16ExtraEn = (u16)(pstCommonIspChnRes->stMhalIspRotCfg).u32ExtraEn;
                stIspRotParam.u16SliceRatio = 0x4b0;
                stIspRotParam.u16ClockRatioBeta = 1000;
                bVal = COMMON_ISP_IsFrameMode(~eRealTimeModeNoHDR, (pstCommonIspChnRes->stMhalIspInputCfg).eInput);
                if (bVal == 0)
                {
                    stIspRotParam.u32RotAction = stIspRotParam.u32RotAction & 0xfffffffd;
                    stIspRotParam.u16Fps = (u16)pIspChData->_u32IspSnrFpsInfo;
                }
                else
                {
                    stIspRotParam.u32RotAction = stIspRotParam.u32RotAction | 2;
                    stIspRotParam.u16Fps = (u16)(pstCommonIspChnRes->stMhalIspRotCfg).u32MaxFps;
                }
                ISPMID_DBG("[%s] W=%d, H=%d, fps=%d, E=%d, RotAction=0x%X\n", __FUNCTION__, (u32)stIspRotParam.u16FrameWidth, (u32)stIspRotParam.u16FrameHeight, (u32)stIspRotParam.u16Fps, (u32)stIspRotParam.u16ExtraEn, stIspRotParam.u32RotAction);
                u8Val = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR, (pstCommonIspChnRes->stMhalIspInputCfg).eInput);
                nReqSize = DRV_ISP_RotCalBufSize(&stIspRotParam, (u16)u8Val, 1);
                if (nReqSize != 0)
                {
                    s32Val = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId, ptMemAlloc, cVals, nReqSize,
                                                       (ss_phys_addr_t *)&u64Val, &pVal, (ss_miu_addr_t *)&u64Val2, 0);
                    if (s32Val == -1)
                    {
                        u32Val = IspLogGetEn();
                        if (u32Val & 2)
                        {
                            CamOsPrintf("Failed to allocate TURN physical memory, req size = 0x%X\n", nReqSize);
                        }
                        COMMON_ISP_3dnrReleaseBuffer(pIspChData, 0, 0x01);
                        s32Val = -1;
                        goto next;
                    }
                    CamOsMemset(pVal, 0, nReqSize);
                    (pIspChData->stIspRotBufPoolInfo).nBufSize = nReqSize;
                    (pIspChData->stIspRotBufPoolInfo).nWidth = u32InWidth;
                    (pIspChData->stIspRotBufPoolInfo).nHeight = u32InHeight;
                    (pIspChData->stIspRotBufPoolInfo).pVirt = pVal;
                    (pIspChData->stIspRotBufPoolInfo).nPitch = u32InWidth;
                    (pIspChData->stIspRotBufPoolInfo).nPhysAddr = u64Val;
                    (pIspChData->stIspRotBufPoolInfo).nMiuAddr = u64Val2;
                    ISP_PART(stIspRotParam.u32RotBaseAddr, u32, 0) = u64Val2;
                    ISP_PART(stIspRotParam.u32RotBaseAddr, u32, 4) = ISP_PART(u64Val2, u32, 4);
                }
                CamOsMemcpy(&pIspChData->_stIspRotCfgParam, &stIspRotParam, 0x58);
            }
        }
    }
    s32Val = 0;
next:
    return s32Val;
}

int CameraIspAlgo_FPN_AllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, u32 nWidth, u32 nHeight)
{
    return 0;
}

void COMMON_ISP_3dnrGetConfigByLevel(MS_U32 n3DnrLevel, MS_U32 *pnDnrEngineToEnableNum, Isp3dnrCompressLevel_e *ptDnrEngineCompressLevel)
{
    Isp3dnrCompressLevel_e stIsp3dnrCompressLevel;

    switch (n3DnrLevel)
    {
    case 1:
        *pnDnrEngineToEnableNum = 1;
        stIsp3dnrCompressLevel = eIsp3DNRCompressLevel_4;
        break;
    case 2:
        *pnDnrEngineToEnableNum = 1;
        stIsp3dnrCompressLevel = eIsp3DNRCompressLevel_5;
        break;
    case 3:
        *pnDnrEngineToEnableNum = 1;
        stIsp3dnrCompressLevel = eIsp3DNRCompressLevel_6;
        break;
    case 4:
        *pnDnrEngineToEnableNum = 1;
        stIsp3dnrCompressLevel = eIsp3DNRCompressLevel_7;
        break;
    case 5:
        *pnDnrEngineToEnableNum = 1;
        *ptDnrEngineCompressLevel = eIsp3DNRCompressLevel_1;
        goto next;
    case 6:
        *pnDnrEngineToEnableNum = 1;
        stIsp3dnrCompressLevel = eIsp3DNRCompressLevel_2;
        break;
    case 7:
        *pnDnrEngineToEnableNum = 1;
        stIsp3dnrCompressLevel = eIsp3DNRCompressLevel_3;
        break;
    default:
        *pnDnrEngineToEnableNum = 0;
        *ptDnrEngineCompressLevel = eIsp3DNRCompressLevel_0;
        goto next;
    }
    *ptDnrEngineCompressLevel = stIsp3dnrCompressLevel;
next:
    ptDnrEngineCompressLevel[1] = eIsp3DNRCompressLevel_0;
    if (1 < *pnDnrEngineToEnableNum)
    {
        *pnDnrEngineToEnableNum = 1;
    }
    return;
}

int COMMON_ISP_3dnrAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    MS_BOOL bVal;
    u32 u32Val;
    u32 u32Val2;
    char *szFmt;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    int s32Val;
    u32 u32Val5;
    MS_U32 stMSU32;
    void *pVal;
    MS_U32 stMSU322;
    u64 u64Val;
    u64 u64Val2;
    Isp3dnrCompressLevel_e stIsp3dnrCompressLevels[2];
    char cVals[16];

    pVal = (void *)0;
    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    cVals[4] = 0;
    cVals[5] = 0;
    cVals[6] = 0;
    cVals[7] = 0;
    cVals[8] = 0;
    cVals[9] = 0;
    cVals[10] = 0;
    cVals[11] = 0;
    cVals[12] = 0;
    cVals[13] = 0;
    cVals[14] = 0;
    cVals[15] = 0;
    stMSU322 = 0;
    stIsp3dnrCompressLevels[0] = eIsp3DNRCompressLevel_0;
    stIsp3dnrCompressLevels[1] = 0;
    u64Val = 0;
    u64Val2 = 0;
    if (((pstCommonIspChnRes->stMhalIspAlloc).alloc ==
         NULL) ||
        ((pstCommonIspChnRes->stMhalIspAlloc).free == NULL))
    {
        ptMemAlloc = (MHalIspAllocPhyMem_t *)0;
    }
    else
    {
        ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
    }
    bVal = HalIspIsModuleAfterRot(E_ISP_MODULE_3DNR);
    stMSU32 = u32InWidth;
    if (((bVal != 0) &&
         (bVal = COMMON_ISP_IsRotMode((pstCommonIspChnRes->stMhalIspRotCfg).enRotType), bVal != 0)) &&
        (!(u32AllocFailStatus & 4)))
    {
        stMSU32 = u32InHeight;
        u32InHeight = u32InWidth;
    }
    COMMON_ISP_3dnrGetConfigByLevel((pstCommonIspChnRes->stMhalIspInputCfg).u323DNRLevel, &stMSU322, stIsp3dnrCompressLevels);
    if (stMSU322 == 0)
    {
    next:
        s32Val = -1;
        goto next4;
    }
    u32Val = HalIsp3dnrGetBnRatio();
    pIspChData->_uIsp3dnrBnRatio = u32Val;
    (pIspChData->_stIspDnrCfgAttr).eCompressLevel = stIsp3dnrCompressLevels[0];
    (pIspChData->_stIspDnrCfgAttr).u16InWidth = (u16)stMSU32;
    (pIspChData->_stIspDnrCfgAttr).u16InHeight = (u16)u32InHeight;
    (pIspChData->_stIspDnrCfgAttr).ePreHistDS = E_ISP_DNR_PREHIST_DS_1_8;
    ISPMID_DBG("[%s] level=%d, w=%d, h=%d\n", __FUNCTION__, (pstCommonIspChnRes->stMhalIspInputCfg).u323DNRLevel, stMSU32, u32InHeight);
    if ((*(int *)((int)&(pIspChData->stIsp3dnrHistBufPoolInfo).nMiuAddr + 4) == 0 &&
         (int)(pIspChData->stIsp3dnrHistBufPoolInfo).nMiuAddr == 0) &&
        (u32Val = DRV_ISP_3dnrGetHistBufSize(&pIspChData->_stIspDnrCfgAttr), u32Val != 0))
    {
        CamOsStrncpy(cVals, "DNR0_INFO1", 15);
        s32Val = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId, ptMemAlloc, cVals, u32Val, (ss_phys_addr_t *)&u64Val,
                                           &pVal, (ss_miu_addr_t *)&u64Val2, 0);
        if (s32Val != -1)
        {
            CamOsMemset(pVal, 0, 4);
            (pIspChData->stIsp3dnrHistBufPoolInfo).nWidth = stMSU32;
            (pIspChData->stIsp3dnrHistBufPoolInfo).nHeight = u32InHeight;
            (pIspChData->stIsp3dnrHistBufPoolInfo).pVirt = pVal;
            (pIspChData->stIsp3dnrHistBufPoolInfo).nBufSize = u32Val;
            (pIspChData->stIsp3dnrHistBufPoolInfo).nPitch = stMSU32;
            (pIspChData->stIsp3dnrHistBufPoolInfo).nPhysAddr = u64Val;
            (pIspChData->stIsp3dnrHistBufPoolInfo).nMiuAddr = u64Val2;
            (pIspChData->_stIspDnrCfgAttr).u32HistBaseAddr = u64Val2;
            goto next3;
        }
        COMMON_ISP_3dnrReleaseBuffer(pIspChData, 0x01, 0);
        u32Val2 = IspLogGetEn();
        if (!(u32Val2 & 2))
            goto next;
        szFmt = "[%s] Fail to allocate HIST buffer!!!!!\n";
    next2:
        s32Val = -1;
        CamOsPrintf(szFmt, __FUNCTION__);
    }
    else
    {
    next3:
        if ((*(int *)((int)&(pIspChData->stIsp3dnrRefBufPoolInfo).nMiuAddr + 4) == 0 &&
             (int)(pIspChData->stIsp3dnrRefBufPoolInfo).nMiuAddr == 0) &&
            (u32Val = DRV_ISP_3dnrGetRefBufSize(&pIspChData->_stIspDnrCfgAttr), u32Val != 0))
        {
            CamOsStrncpy(cVals, "DNR0_INFO0", 15);
            s32Val = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId, ptMemAlloc, cVals, u32Val,
                                               (ss_phys_addr_t *)&u64Val, &pVal, (ss_miu_addr_t *)&u64Val2, 0);
            if (s32Val == -1)
            {
                COMMON_ISP_3dnrReleaseBuffer(pIspChData, 0x01, 0);
                u32Val2 = IspLogGetEn();
                if (!(u32Val2 & 2))
                    goto next;
                szFmt = "[%s] Fail to allocate REF buffer!!!!!\n";
                goto next2;
            }
            CamOsMemset(pVal, 0, 4);
            (pIspChData->stIsp3dnrRefBufPoolInfo).nWidth = stMSU32;
            (pIspChData->stIsp3dnrRefBufPoolInfo).nHeight = u32InHeight;
            (pIspChData->stIsp3dnrRefBufPoolInfo).pVirt = pVal;
            (pIspChData->stIsp3dnrRefBufPoolInfo).nBufSize = u32Val;
            (pIspChData->stIsp3dnrRefBufPoolInfo).nPitch = stMSU32;
            (pIspChData->stIsp3dnrRefBufPoolInfo).nPhysAddr = u64Val;
            (pIspChData->stIsp3dnrRefBufPoolInfo).nMiuAddr = u64Val2;
            *(u64 *)(pIspChData->_stIspDnrCfgAttr).u32RefBaseRdmaAddr = u64Val2;
            *(u64 *)(pIspChData->_stIspDnrCfgAttr).u32RefBaseWdmaAddr = u64Val2;
        }
        if (*(int *)((int)&(pIspChData->stIsp3dnrMotBufPoolInfo).nMiuAddr + 4) == 0 &&
            (int)(pIspChData->stIsp3dnrMotBufPoolInfo).nMiuAddr == 0)
        {
            u32Val = DRV_ISP_TnrGetBufSize(&pIspChData->_stIspDnrCfgAttr);
            CamOsPrintf(">>>>>>>>wh %dx%d, size %d \n", (u32)(pIspChData->_stIspDnrCfgAttr).u16InWidth, (u32)(pIspChData->_stIspDnrCfgAttr).u16InHeight, u32Val);
            bVal = COMMON_ISP_IsFrameMode(~eRealTimeModeNoHDR, (pstCommonIspChnRes->stMhalIspInputCfg).eInput);
            if ((bVal != 0) &&
                (bVal = HalIspTnrIsEnablePingPong((pstCommonIspChnRes->stMhalIspInputCfg).u323DNRLevel),
                 bVal != 0))
            {
                u32Val <<= 1;
            }
            if (u32Val != 0)
            {
                CamOsStrncpy(cVals, "DNR0_INFO2", 15);
                s32Val = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId, ptMemAlloc, cVals, u32Val,
                                                   (ss_phys_addr_t *)&u64Val, &pVal, (ss_miu_addr_t *)&u64Val2, 0);
                if (s32Val == -1)
                {
                    COMMON_ISP_3dnrReleaseBuffer(pIspChData, 0x01, 0);
                    u32Val2 = IspLogGetEn();
                    if (!(u32Val2 & 2))
                        goto next;
                    szFmt = "[%s] Fail to allocate MOT buffer!!!!!\n";
                    goto next2;
                }
                CamOsMemset(pVal, 0, u32Val);
                (pIspChData->stIsp3dnrMotBufPoolInfo).nBufSize = u32Val;
                (pIspChData->stIsp3dnrMotBufPoolInfo).nWidth = stMSU32;
                (pIspChData->stIsp3dnrMotBufPoolInfo).nHeight = u32InHeight;
                (pIspChData->stIsp3dnrMotBufPoolInfo).pVirt = pVal;
                (pIspChData->stIsp3dnrMotBufPoolInfo).nPitch = stMSU32;
                (pIspChData->stIsp3dnrMotBufPoolInfo).nPhysAddr = u64Val;
                (pIspChData->stIsp3dnrMotBufPoolInfo).nMiuAddr = u64Val2;
                bVal = COMMON_ISP_IsFrameMode(~eRealTimeModeNoHDR, (pstCommonIspChnRes->stMhalIspInputCfg).eInput);
                if ((bVal != 0) &&
                    (bVal = HalIspTnrIsEnablePingPong((pstCommonIspChnRes->stMhalIspInputCfg).u323DNRLevel),
                     bVal != 0))
                {
                    u32Val5 = u32Val >> 1;
                    ISPMID_DBG("[%s] TNR PingPong Addr=(0x%llx,0x%llx), Size=(%d,%d)\n", __FUNCTION__, u64Val2, u64Val2 + u32Val5, DRV_ISP_TnrGetBufSize(&pIspChData->_stIspDnrCfgAttr), u32Val);
                    (pIspChData->stIsp3dnrMotBufPoolInfo).nBufSize = u32Val5;
                }
                *(u64 *)(pIspChData->_stIspMotCfgAttr).u32MotBaseRdmaAddr = u64Val2;
                *(u64 *)(pIspChData->_stIspMotCfgAttr).u32MotBaseWdmaAddr = u64Val2;
            }
        }
        s32Val = 0;
    }
next4:
    return s32Val;
}







int COMMON_ISP_WdrReleaseBuffer(CommonIspChData_t *pIspChData)
{
    ss_miu_addr_t *pVal;

    if (pIspChData->hHwWdrBufPoolHandler != (void *)0)
    {
        BufPoolRelease(pIspChData->hHwWdrBufPoolHandler);
        pIspChData->hHwWdrBufPoolHandler = (BufPoolHandle)0;
    }
    pVal = &(pIspChData->stIspWdrBufPoolInfo).nMiuAddr;
    if ((int)*pVal != 0 || *(int *)((int)&(pIspChData->stIspWdrBufPoolInfo).nMiuAddr + 4) != 0)
    {
        COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pVal, (pIspChData->stIspWdrBufPoolInfo).pVirt,
                                 (pIspChData->stIspWdrBufPoolInfo).nBufSize);
    }
    CamOsMemset(&pIspChData->stIspWdrBufPoolInfo, 0, 0x28);
    return 0;
}

int COMMON_ISP_WdrAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    MS_BOOL bVal;
    u32 nReqSize;
    u32 u32Val;
    BufPoolHandle Handle;
    BufHandle stBufHandle;
    int s32Val;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    MS_U32 stMSU32;
    void *pVal;
    u64 u64Val;
    u64 u64Val2;
    char cVals[16];

    pVal = (void *)0;
    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    cVals[4] = 0;
    cVals[5] = 0;
    cVals[6] = 0;
    cVals[7] = 0;
    cVals[8] = 0;
    cVals[9] = 0;
    cVals[10] = 0;
    cVals[11] = 0;
    cVals[12] = 0;
    cVals[13] = 0;
    cVals[14] = 0;
    cVals[15] = 0;
    u64Val = 0;
    u64Val2 = 0;
    if (*(int *)((int)&(pIspChData->stIspWdrBufPoolInfo).nMiuAddr + 4) == 0 &&
        (int)(pIspChData->stIspWdrBufPoolInfo).nMiuAddr == 0)
    {
        ptMemAlloc = (MHalIspAllocPhyMem_t *)0;
        if (((pstCommonIspChnRes->stMhalIspAlloc).alloc !=
             NULL) &&
            (ptMemAlloc = (MHalIspAllocPhyMem_t *)0,
             (pstCommonIspChnRes->stMhalIspAlloc).free != NULL))
        {
            ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
        }
        if (pIspChData->hHwWdrBufPoolHandler == (BufPoolHandle)0)
        {
            bVal = HalIspIsModuleAfterRot(E_ISP_MODULE_WDR);
            stMSU32 = u32InWidth;
            if (((bVal != 0) &&
                 (bVal = COMMON_ISP_IsRotMode((pstCommonIspChnRes->stMhalIspRotCfg).enRotType),
                  bVal != 0)) &&
                (!(u32AllocFailStatus & 4)))
            {
                stMSU32 = u32InHeight;
                u32InHeight = u32InWidth;
            }
            nReqSize = IspMLoadGetWdrSize();
            if (nReqSize == 0)
                goto next;
            CamOsStrncpy(cVals, "ISP0_WDR0", 15);
            s32Val = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId, ptMemAlloc, cVals, nReqSize,
                                               (ss_phys_addr_t *)&u64Val, &pVal, (ss_miu_addr_t *)&u64Val2, 0x01);
            if (s32Val == -1)
            {
                COMMON_ISP_WdrReleaseBuffer(pIspChData);
                u32Val = IspLogGetEn();
                if (u32Val & 2)
                {
                    CamOsPrintf("Failed to allocate WDR physical memory, req size = 0x%X\n", nReqSize);
                    s32Val = -1;
                    goto next2;
                }
            }
            else
            {
                CamOsMemset(pVal, 0, nReqSize);
                (pIspChData->stIspWdrBufPoolInfo).nMiuAddr = u64Val2;
                (pIspChData->stIspWdrBufPoolInfo).pVirt = pVal;
                (pIspChData->stIspWdrBufPoolInfo).nPhysAddr = u64Val;
                (pIspChData->stIspWdrBufPoolInfo).nBufSize = nReqSize;
                (pIspChData->stIspWdrBufPoolInfo).nWidth = stMSU32;
                (pIspChData->stIspWdrBufPoolInfo).nHeight = u32InHeight;
                (pIspChData->stIspWdrBufPoolInfo).nPitch = stMSU32;
                Handle = BufPoolInit(1, nReqSize, u64Val, pVal,
                                     u64Val2);
                pIspChData->hHwWdrBufPoolHandler = Handle;
                if (Handle != (BufPoolHandle)0)
                {
                    stBufHandle = BufPoolGet(Handle);
                    pIspChData->hWdrBufHndOutput[0] = stBufHandle;
                    goto next;
                }
                ISPMID_ERR("[%s] WDR BufPoolInit fail!!\n", __FUNCTION__);
            }
        }
        s32Val = -1;
    }
    else
    {
    next:
        s32Val = 0;
    }
next2:
    return s32Val;
}

int COMMON_ISP_StatsReleaseBuffer(CommonIspChData_t *pIspChData)
{
    ss_miu_addr_t *pVal;
    int s32Val;

    if (pIspChData == (CommonIspChData_t *)0)
    {
        s32Val = -1;
    }
    else
    {
        if (pIspChData->hIspStatsBufPoolHnd != (void *)0)
        {
            BufPoolRelease(pIspChData->hIspStatsBufPoolHnd);
        }
        pIspChData->hIspStatsBufPoolHnd = (BufPoolHandle)0;
        pIspChData->hIspStatsBufWorkingHnd = (BufHandle)0;
        pVal = &(pIspChData->stIspStatsBufPoolInfo).nMiuAddr;
        if ((int)*pVal != 0 || *(int *)((int)&(pIspChData->stIspStatsBufPoolInfo).nMiuAddr + 4) != 0)
        {
            COMMON_ISP_FreeDmaBuffer(pIspChData->_uIspDevId, *pVal, (pIspChData->stIspStatsBufPoolInfo).pVirt,
                                     (pIspChData->stIspStatsBufPoolInfo).nBufSize);
        }
        CamOsMemset(&pIspChData->stIspStatsBufPoolInfo, 0, 0x28);
        s32Val = 0;
    }
    return s32Val;
}

int COMMON_ISP_StatsAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    ss_phys_addr_t PhysBase;
    void *pVirtBase;
    u32 u32Val;
    u32 u32Val2;
    MS_BOOL bVal;
    u32 nBufSize;
    BufPoolHandle stBufPoolHandle;
    u32 u32Val3;
    MHalIspAllocPhyMem_t *ptMemAlloc;
    MS_U32 nReqSize;
    MS_U32 stMSU32;
    int s32Val;
    void *pVal;
    u64 u64Val;
    u64 u64Val2;
    char cVals[11];

    u64Val = 0;
    u64Val2 = 0;
    pVal = (void *)0;
    memcpy(cVals, "ISP0_STATS", 11);
    if (*(int *)((int)&(pIspChData->stIspStatsBufPoolInfo).nMiuAddr + 4) == 0 &&
        (int)(pIspChData->stIspStatsBufPoolInfo).nMiuAddr == 0)
    {
        if (((pstCommonIspChnRes->stMhalIspAlloc).alloc ==
             NULL) ||
            ((pstCommonIspChnRes->stMhalIspAlloc).free == NULL))
        {
            ptMemAlloc = (MHalIspAllocPhyMem_t *)0;
        }
        else
        {
            ptMemAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
        }
        bVal = HalIspIsModuleAfterRot(E_ISP_MODULE_STATS);
        stMSU32 = u32InWidth;
        if (((bVal != 0) &&
             (bVal = COMMON_ISP_IsRotMode((pstCommonIspChnRes->stMhalIspRotCfg).enRotType),
              bVal != 0)) &&
            (!(u32AllocFailStatus & 4)))
        {
            stMSU32 = u32InHeight;
            u32InHeight = u32InWidth;
        }
        s32Val = DRV_ISP_GetHwStatisticsBufferSize();
        u32Val3 = s32Val + 15;
        if ((int)u32Val3 < 0)
        {
            u32Val3 = s32Val + 0x1e;
        }
        if ((u32Val3 & 0xfffffff0) != 0)
        {
            bVal = COMMON_ISP_IsFrameMode(~eRealTimeModeNoHDR, (pstCommonIspChnRes->stMhalIspInputCfg).eInput);
            if (bVal == 0)
            {
                nReqSize = ((int)u32Val3 >> 4) << 5;
                u32Val3 = 2;
            }
            else
            {
                nReqSize = ((int)u32Val3 >> 4) << 7;
                u32Val3 = 8;
            }
            s32Val = COMMON_ISP_AllocDmaBuffer(pIspChData->_uIspDevId, ptMemAlloc, cVals, nReqSize,
                                               (ss_phys_addr_t *)&u64Val, &pVal, (ss_miu_addr_t *)&u64Val2,
                                               ptMemAlloc != (MHalIspAllocPhyMem_t *)0);
            u32Val2 = ISP_PART(u64Val2, u32, 4);
            u32Val = u64Val2;
            pVirtBase = pVal;
            if (s32Val == -1)
            {
                COMMON_ISP_StatsReleaseBuffer(pIspChData);
                u32Val3 = IspLogGetEn();
                s32Val = -1;
                if (u32Val3 & 2)
                {
                    CamOsPrintf("Failed to allocate Stats physical memory, req size = 0x%X\n", nReqSize);
                }
                goto next;
            }
            PhysBase = u64Val;
            (pIspChData->stIspStatsBufPoolInfo).nBufSize = nReqSize;
            (pIspChData->stIspStatsBufPoolInfo).pVirt = pVal;
            (pIspChData->stIspStatsBufPoolInfo).nPhysAddr = u64Val;
            (pIspChData->stIspStatsBufPoolInfo).nWidth = stMSU32;
            (pIspChData->stIspStatsBufPoolInfo).nHeight = u32InHeight;
            (pIspChData->stIspStatsBufPoolInfo).nMiuAddr = u64Val2;
            (pIspChData->stIspStatsBufPoolInfo).nPitch = stMSU32;
            nBufSize = ((nReqSize) / (u32Val3));
            stBufPoolHandle = BufPoolInit(u32Val3, nBufSize, PhysBase, pVirtBase, ((u64)(u32Val2) << 32 | (u32)(u32Val)));
            pIspChData->hIspStatsBufPoolHnd = stBufPoolHandle;
            if (stBufPoolHandle == (BufPoolHandle)0)
            {
                s32Val = -1;
                COMMON_ISP_StatsReleaseBuffer(pIspChData);
                goto next;
            }
        }
    }
    s32Val = 0;
next:
    return s32Val;
}

int COMMON_ISP_HdrPipeReleaseBuffer(CommonIspChData_t *pIspChData)
{
    return 0;
}

int COMMON_ISP_HdrPipeAllocateBuffer(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, MS_U32 u32AllocFailStatus)
{
    return 0;
}

int COMMON_ISP_MloadInit(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    MloadMemAllocator_t *ptMemAllocator;
    MLOAD_HANDLE handle;
    int s32Val;
    u32 u32Val;

    ptMemAllocator = (MloadMemAllocator_t *)0;
    if (((pstCommonIspChnRes->stMhalIspAlloc).alloc !=
         NULL) &&
        (ptMemAllocator = (MloadMemAllocator_t *)0,
         (pstCommonIspChnRes->stMhalIspAlloc).free != NULL))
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
        bVal = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR, (pstCommonIspChnRes->stMhalIspInputCfg).eInput);
        if (bVal != 0)
        {
            s32Val = IspMLoadNextFrame(handle);
            pIspChData->_nIspMloadBufId = s32Val;
            if (s32Val == -1)
            {
                u32Val = IspLogGetEn();
                if (!(u32Val & 2))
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

    if (pIspChData == (CommonIspChData_t *)0)
    {
        return -1;
    }
    bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (bVal == 0)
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
    MS_CAM_MIRRORFLIPTYPE stMSCAMMIRRORFLIPTYPEs[2];

    switch (pIspChData->_eIspRotationType)
    {
    case eIspRotationType_90:
    case eIspRotationType_270:
        stMSCAMMIRRORFLIPTYPEs[0].eMirrorFlip = CAMSENSOR_M0F0R1;
        break;
    case eIspRotationType_180:
        stMSCAMMIRRORFLIPTYPEs[0].eMirrorFlip = CAMSENSOR_M1F1R0;
        break;
    case eIspRotationType_Mirror:
        stMSCAMMIRRORFLIPTYPEs[0].eMirrorFlip = CAMSENSOR_M1F0R0;
        break;
    case eIspRotationType_Flip:
        stMSCAMMIRRORFLIPTYPEs[0].eMirrorFlip = CAMSENSOR_M0F1R0;
        break;
    case eIspRotationType_90_Mirror:
    case eIspRotationType_270_Mirror:
        stMSCAMMIRRORFLIPTYPEs[0].eMirrorFlip = CAMSENSOR_M1F0R1;
        break;
    default:
        stMSCAMMIRRORFLIPTYPEs[0].eMirrorFlip = CAMSENSOR_M0F0R0;
    }
    DrvAlgo_IF_IQ_SetMirrorFlip(pIspChData->tIq[pIspChData->_uIspIqActIndex].hIq, stMSCAMMIRRORFLIPTYPEs);
    return;
}

void COMMON_ISP_3aIqConfig(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    HAL_ISP_HANDLE stHALISPHANDLE;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if ((stDRVISPHANDLE != (DRV_ISP_HANDLE)0) &&
        (stHALISPHANDLE = COMMON_ISP_GetHalHnd(uDevId), stHALISPHANDLE != (HAL_ISP_HANDLE)0))
    {
        bVal = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
        HalIspIqInitCfgCameraOpen(g_stDrvIspHnd[uDevId].hHalIspHnd, (pIspChData->_stIspCfgAttr).u16IQWidth,
                                  (pIspChData->_stIspCfgAttr).u16IQHeight, bVal);
        DRV_ISP_3aStatisticConfig(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->_stIspCfgAttr);
        bVal = COMMON_ISP_IsGamma16to12(pIspChData->_eIspRunMode, (pIspChData->stHdrCfg).eHDRMode,
                                        pIspChData->_eIspOpenPixelFmtDomain);
        HalIspGamma16to12Enable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 0, bVal);
        bVal = COMMON_ISP_IsGamma16to12(pIspChData->_eIspRunMode, (pIspChData->stHdrCfg).eHDRMode,
                                        pIspChData->_eIspOpenPixelFmtDomain);
        HalIspGamma16to12Enable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 1, bVal);
        return;
    }
    return;
}


void COMMON_ISP_SwitchIqIndex(CommonIspChData_t *pIspChData)
{
    u32 u32Mod0;
    IqInfo_t *src;

    u32Mod0 = (u32)(pIspChData->_uIspIqActIndex + 1) % (u32)(3);
    pIspChData->_uIspIqActIndex = u32Mod0;
    if (u32Mod0 == 0)
    {
        src = pIspChData->tIq + 2;
    }
    else
    {
        src = (IqInfo_t *)((int)pIspChData + (u32Mod0 - 1) * 0x7f10 + 0x1f0);
    }
    CamOsMemcpy(pIspChData->tIq + u32Mod0, src, 0x7f10);
    return;
}

void COMMON_ISP_SwitchIqPerFrameIndex(CommonIspChData_t *pIspChData)
{
    u32 u32Mod0;
    HalIspRegShadowPerFrame_t *src;

    u32Mod0 = (u32)(pIspChData->_uIspIqPerFrameActIndex + 1) % (u32)(9);
    pIspChData->_uIspIqPerFrameActIndex = u32Mod0;
    if (u32Mod0 == 0)
    {
        src = pIspChData->tIqShdPerFrame + 8;
    }
    else
    {
        src = (HalIspRegShadowPerFrame_t *)(pIspChData->tIq[2].tIqOutput.tMload.Shd.i6dc_wdr_loc + u32Mod0 * 0x938 + 0x148);
    }
    CamOsMemcpy(pIspChData->tIqShdPerFrame + u32Mod0, src, 0x1270);
    return;
}


void COMMON_ISP_SyncIqShdPerFrame(CommonIspChData_t *pIspChData)
{
    CamOsMemcpy(pIspChData->tIqShdPerFrame + pIspChData->_uIspIqPerFrameActIndex,
                &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tIsp.ShdPerFrame, 0x1270);
    CamOsMemcpy(pIspChData->tIqMloadPerFrame + pIspChData->_uIspIqPerFrameActIndex,
                &pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tMload, 0x36f0);
    return;
}




void CameraISP_UpdateIqDirtyShd(CommonIspChData_t *pChData)
{
    u32 u32Val;
    DrvMloadShd_t *dest;

    u32Val = pChData->_uIspIqActIndex;
    CamOsMemcpy(pChData->tIq[u32Val].tIqOutput.tIsp.dirtyShd,
                pChData->tIq[u32Val].tIqOutput.tIsp.dirty, 0x3e);
    dest = &pChData->tIq[u32Val].tIqOutput.tMload;
    CamOsMemcpy(dest, dest, 0);
    CamOsMemcpy(pChData->tIq[u32Val].tIqOutput.tMload.dirtyShd,
                pChData->tIq[u32Val].tIqOutput.tMload.dirty, 10);
    return;
}

void COMMON_ISP_UpdateIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState)
{
    u32 u32Mod0;
    u32 u32Mod1;
    MS_BOOL bVal;
    MS_U32 stMSU32;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    IspAllStats_t *ptStats;
    MS_BOOL bVal2;

    u32Val = pIspChData->_uIspCus3aFlag;
    ptStats = (IspAllStats_t *)0;
    if ((u32Val & 0x100) != 0)
    {
        ptStats = &pIspChData->_pstIspAllStatsRefBuf;
    }
    if (eIspRunState == E_ISP_STATE_RUNTIME)
    {
        bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (bVal == 0)
        {
            bVal2 = false;
            if (u32Val & 0x20)
            {
                return;
            }
        }
        else
        {
            stMSU32 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId);
            if (stMSU32 == 1)
            {
                return;
            }
            bVal2 = false;
        }
    }
    else if (eIspRunState == E_ISP_STATE_SET_AWB)
    {
        bVal2 = pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE;
        bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        if ((bVal != 0) && (stMSU32 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId), 1 < stMSU32))
        {
            return;
        }
    }
    else
    {
        bVal2 = true;
        if (eIspRunState != E_ISP_STATE_INIT)
        {
            return;
        }
    }
    u32Val = (u32)pIspChData->_u64IspFrameCount;
    u32Val3 = (pIspChData->stIsp3aFrameCntInfo).nIsp3aFramePeriodTotal;
    if ((pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoAwbPerFrame <= u32Val)
    {
        if (pIspChData->_bIspInject3aProc == 0x01)
        {
            u32Val2 = 7;
        }
        else
        {
            u32Val2 = 4;
        }
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoAwb = u32Val2;
    }
    bVal = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
    u32Mod0 = (u32)(u32Val) % (u32)(u32Val3);
    u32Val4 = 1 << (u32Mod0 & 0xff);
    if (bVal != 0)
    {
        if (((u32Val4 & (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoIq) != 0) || (bVal2))
        {
            COMMON_ISP_SwitchIqIndex(pIspChData);
        }
        COMMON_ISP_SwitchIqPerFrameIndex(pIspChData);
    }
    if ((u32Val4 & (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoAe) != 0)
    {
        pIspChData->u32DoAeCount = pIspChData->u32DoAeCount + 1;
        LIBCAMERA_CameraIspAlgoDoAe(pIspChData, ptStats);
    }
    if ((u32Val4 & (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoAwb) != 0)
    {
        pIspChData->u32DoAwbCount = pIspChData->u32DoAwbCount + 1;
        LIBCAMERA_CameraIspAlgoDoAwb(pIspChData, ptStats);
    }
    LIBCAMERA_CameraIspAlgoRefreshIqGainData(pIspChData);
    if (((u32Val4 & (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoIq) != 0) || (bVal2))
    {
        LIBCAMERA_CameraIspAlgoDoIq(pIspChData, ptStats);
    }
    LIBCAMERA_CameraIspAlgoDoIqPerFrame(pIspChData, ptStats);
    CameraISP_UpdateIqDirtyShd(pIspChData);
    COMMON_ISP_SyncIqShdPerFrame(pIspChData);
    (pIspChData->tDbgInfo).nAwbR = (u32)(pIspChData->tAwb).tAwbOutput.tGain.nRgain;
    (pIspChData->tDbgInfo).nAwbGR = (u32)(pIspChData->tAwb).tAwbOutput.tGain.nGrgain;
    (pIspChData->tDbgInfo).nAwbGB = (u32)(pIspChData->tAwb).tAwbOutput.tGain.nGbgain;
    (pIspChData->tDbgInfo).nAwbB = (u32)(pIspChData->tAwb).tAwbOutput.tGain.nBgain;
    u32Mod1 = (u32)(u32Val) % (u32)(6);
    (pIspChData->tDbgInfo).nLastFrameIndex = u32Mod1;
    (pIspChData->tDbgInfo).Shutter[u32Mod1] = (pIspChData->tAe).tAeOutput.Shutter;
    (pIspChData->tDbgInfo).SensorGain[u32Mod1] = (pIspChData->tAe).tAeOutput.SensorGain;
    (pIspChData->tDbgInfo).ColorTmp[u32Mod1] = (u32)(pIspChData->tAwb).tAwbOutput.nColorTmp;
    COMMON_ISP_PROC_FrameMetaDataInfoSaveToPool(pIspChData);
    return;
}

int COMMON_ISP_ProcFrameIQ(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState)
{
    u32 u32Mod0;
    MS_BOOL bVal;
    u64 u64Val;
    u8 u8Val;
    MS_BOOL bVal2;
    u8 u8Val2;
    MS_U32 stMSU32;
    HAL_ISP_HANDLE stHALISPHANDLE;
    int s32Val;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    u32 u32IspAeOutputParamFrameDiff;
    u32 u32IspShadowFrmCntDiff;
    MS_BOOL bVal3;
    MS_U64 stMSU64;
    u64 uFrameID;
    u32 u32Val5;

    if (eIspRunState == E_ISP_STATE_EXEC_SENSOR)
    {
        u32Val4 = 0x10;
        bVal = false;
    }
    else if (eIspRunState < (E_ISP_STATE_EXEC_SENSOR | E_ISP_STATE_INIT))
    {
        if (eIspRunState == E_ISP_STATE_INIT)
        {
            bVal2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (bVal2 == 0)
            {
                u32Val4 = 2;
            }
            else
            {
                u32Val4 = 0x22;
            }
            bVal = false;
            if (g_nIspDbgSkipFuncFlag & 0x10)
            {
                if (bVal2 == 0)
                {
                    u32Val4 |= 1;
                    bVal = false;
                }
                else
                {
                    u32Val4 |= 0x11;
                    bVal = false;
                }
            }
        }
        else if (eIspRunState == E_ISP_STATE_RUNTIME)
        {
            bVal2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (bVal2 == 0)
            {
                u32Val4 = 0x20;
            }
            else
            {
                u32Val4 = 0x60;
            }
            bVal = bVal2 != 0;
        }
        else
        {
        next:
            u32Val4 = 0;
            bVal = false;
        }
    }
    else if (eIspRunState == E_ISP_STATE_SET_AE)
    {
        u8Val2 = COMMON_ISP_IsBypassSensorSetting(pIspChData);
        u32Val4 = (u32)(u8Val2 == 0);
        bVal = false;
        bVal2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (bVal2 != 0)
        {
            u32Val4 |= 0x10;
            bVal = false;
        }
    }
    else
    {
        if (eIspRunState != E_ISP_STATE_SET_AWB)
            goto next;
        if (pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE)
        {
            u32Val4 = 0x20;
        }
        else
        {
            u32Val4 = 0;
        }
        bVal2 = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (bVal2 == 0)
        {
            u32Val4 |= 2;
            bVal = false;
        }
        else
        {
            u32Val4 |= 6;
            bVal = false;
        }
    }
    if ((pIspChData->_uIspCtrlFlag & 0x33) != 0)
    {
        COMMON_ISP_UpdateIQ(pIspChData, eIspRunState);
    }
    u64Val = pIspChData->_u64IspFrameCount;
    u32Val2 = (pIspChData->stIsp3aFrameCntInfo).nIsp3aFramePeriodTotal;
    u8Val = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
    u32Val5 = (u32)u8Val;
    if (u32Val5 != 0)
    {
        stMSU32 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
        u32Val5 = stMSU32 & 0xff;
    }
    bVal2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (bVal2 != 0)
    {
        uFrameID = pIspChData->_u64IspFrameCount;
        if ((eIspRunState == E_ISP_STATE_INIT) || (pIspChData->eAeOpMode == AE_OP_MODE_AOV_SENSOR_AE))
        {
            u32IspAeOutputParamFrameDiff = 0;
            u32IspShadowFrmCntDiff = u32IspAeOutputParamFrameDiff;
            u32Val2 = u32IspAeOutputParamFrameDiff;
        }
        else
        {
            u32IspAeOutputParamFrameDiff = 0;
            u32IspShadowFrmCntDiff = (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffApplyIq;
            u32Val2 = (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffIspGain;
            uFrameID = pIspChData->_u64IspFrameCount;
        }
        goto next3;
    }
    stMSU32 = pIspChData->_uIspSensorBindId;
    if ((u32Val4 & 7) != 0)
    {
        bVal2 = COMMON_ISP_SensorBindExist(stMSU32);
        if ((bVal2 == 0) || (pIspChData->_bIspInject3aProc != 0))
        {
            bVal3 = eIspRunState != E_ISP_STATE_INIT;
            pIspChData->_uIspCurSensorFID = 0;
            pIspChData->_uIspLastSensorFID = 0;
            u32Val4 &= 0xffffffee;
            if (bVal3)
            {
                u32IspShadowFrmCntDiff = (u32)pIspChData->_bIspInject3aProc;
            }
            else
            {
                u32IspShadowFrmCntDiff = 0;
            }
            if (bVal3)
            {
                u32IspShadowFrmCntDiff = __builtin_clz(u32IspShadowFrmCntDiff);
            }
            uFrameID = pIspChData->_u64IspFrameCount;
            if (bVal3)
            {
                u32IspShadowFrmCntDiff >>= 5;
            }
            u32IspAeOutputParamFrameDiff = (u32)(pIspChData->_bIspInject3aProc == 0);
        }
        else
        {
            stMSU64 = COMMON_ISP_GetSensorFrmCnt(pIspChData);
            pIspChData->_uIspCurSensorFID = stMSU64;
            pIspChData->_uIspLastSensorFID = stMSU64;
            u32Val3 = (pIspChData->_stIspSnrInfo).nAEGainDelay;
            u32Val = (pIspChData->_stIspSnrInfo).nAEShutterDelay;
            if (u32Val3 < u32Val)
            {
                u32Val3 = u32Val;
            }
            uFrameID = stMSU64 + 1;
            u32IspShadowFrmCntDiff = u32Val3 + 1;
            u32IspAeOutputParamFrameDiff = 0;
        }
        if (eIspRunState == E_ISP_STATE_INIT)
        {
            uFrameID = 1;
        }
        u32Mod0 = (u32)((int)u64Val) % (u32)(u32Val2);
        u32Val2 = u32IspShadowFrmCntDiff;
        if ((1 << (u32Mod0 & 0xff) & (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoAe) == 0)
        {
            u32Val4 &= 0xfffffffa;
        }
        goto next3;
    }
    u32IspShadowFrmCntDiff = 0;
    if (eIspRunState == E_ISP_STATE_EXEC_SENSOR)
    {
        bVal2 = COMMON_ISP_SensorBindExist(stMSU32);
        if ((bVal2 == 0) || (pIspChData->_bIspInject3aProc != 0))
        {
        next2:
            u32IspAeOutputParamFrameDiff = 0;
            uFrameID = pIspChData->_u64IspFrameCount;
            u32Val2 = 0;
            goto next3;
        }
        uFrameID = COMMON_ISP_GetSensorFrmCnt(pIspChData);
    }
    else
    {
        bVal2 = COMMON_ISP_SensorBindExist(stMSU32);
        if ((bVal2 == 0) || (pIspChData->_bIspInject3aProc != 0))
            goto next2;
        uFrameID = pIspChData->_u64IspMetaInfo;
    }
    u32IspAeOutputParamFrameDiff = 0;
    u32Val2 = u32IspShadowFrmCntDiff;
next3:
    if (((u32Val4 & 1) && (pIspChData->_uIspCtrlFlag & 0x10)) &&
        ((pIspChData->tAe).tAeOutput.Change != 0))
    {
        LIBCAMERA_IspWqAddSensorShutterGain(u32Val5, pIspChData, uFrameID,
                                            (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffSnrShutter,
                                            (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffSnrGain);
    }
    if (((u32Val4 & 3) != 0) && ((pIspChData->_uIspCtrlFlag & 0x30) != 0))
    {
        LIBCAMERA_IspWqAddDGain(pIspChData->_uIspChnId, pIspChData, uFrameID, u32Val2, 1);
    }
    if (((u32Val4 & 2) && ((pIspChData->_uIspCtrlFlag & 3) != 0)) &&
        ((pIspChData->IqNE0).dummy2 != 0xdb))
    {
        LIBCAMERA_IspWqAddIqShadow(pIspChData->_uIspChnId, pIspChData, uFrameID, u32IspShadowFrmCntDiff, 1);
    }
    if ((u32Val4 & 4) && (pIspChData->_uIspCtrlFlag & 0x10))
    {
        LIBCAMERA_IspWqAddAeOutputParam(pIspChData->_uIspChnId, pIspChData,
                                        pIspChData->_u64IspFrameCount + 1,
                                        u32IspAeOutputParamFrameDiff);
    }
    stHALISPHANDLE = COMMON_ISP_GetHalHnd(pIspChData->_uIspDevId);
    if (stHALISPHANDLE == (HAL_ISP_HANDLE)0)
    {
        s32Val = -1;
    }
    else
    {
        if ((u32Val4 & 0x10) &&
            ((pIspChData->_uIspCtrlFlag & 0x10 ||
              (bVal2 = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId), bVal2 == 0))))
        {
            IspMidWorkExecute(&pIspChData->_stIspIqWQ, uFrameID, ISPMID_WORK_PARAM_TYPE_SENSOR, 1, 0);
            COMMON_ISP_SetSensorAeNotify(u32Val5, pIspChData);
        }
        if (u32Val4 & 0x20)
        {
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_WDR, (void *)0);
            pIspChData->nIspApplyIqResultFS = -1;
            pIspChData->nIspApplyDgainResult = -1;
            IspMidWorkExecute(&pIspChData->_stIspIqWQ, uFrameID, ISPMID_WORK_PARAM_TYPE_3A, 1, 0);
            if (pIspChData->nIspApplyIqResultFS != 0)
            {
                pIspChData->u32ApplyIQFsLostCnt = pIspChData->u32ApplyIQFsLostCnt + 1;
                LIBCAMERA_CameraIspApplyIq(g_stCommonIspDev + pIspChData->_uIspDevId, pIspChData->_uIspChnId, 1,
                                           pIspChData->_uIspIqActIndex, pIspChData->_uIspIqPerFrameActIndex);
            }
            if (pIspChData->nIspApplyDgainResult != 0)
            {
                pIspChData->u32ApplyDGainLostCnt = pIspChData->u32ApplyDGainLostCnt + 1;
                LIBCAMERA_CameraIspApplyLastDGain(pIspChData->_uIspChnId, pIspChData, 1);
            }
            if (g_nIspDbgSkipFuncFlag & 0x200)
            {
                COMMON_ISP_ApplyBypassMode(pIspChData, 1);
            }
            DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_WDR, (void *)0);
        }
        s32Val = 0;
        if (bVal)
        {
            IspMidWorkExecute(&pIspChData->_stIspIqWQ, pIspChData->_u64IspFrameCount,
                              ISPMID_WORK_PARAM_TYPE_AE_OUTPUT, 1, 0);
            s32Val = 0;
        }
    }
    return s32Val;
}

void COMMON_ISP_WdrInit(CommonIspChData_t *pIspChData, ss_miu_addr_t nWdr0Addr, ss_miu_addr_t nWdr1Addr)
{
    u8 u8Val;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if ((stDRVISPHANDLE != (DRV_ISP_HANDLE)0) && (nWdr0Addr != 0))
    {
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + uDevId, E_ISP_MODULE_WDR, (void *)0);
        DRV_ISP_WdrSetMloadBuffer(g_stDrvIspHnd + pIspChData->_uIspDevId, nWdr0Addr);
        DRV_ISP_WdrSetLocalSizeEX(g_stDrvIspHnd + pIspChData->_uIspDevId, (pIspChData->_stIspCfgAttr).u16IQWidth,
                                  (pIspChData->_stIspCfgAttr).u16IQHeight, 0x03, 0x03);
        DRV_ISP_WdrMultipleFrameEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0x01);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_WDR, (void *)0);
        u8Val = COMMON_ISP_IsBayer(eCameraPixelFmtDomain_Invalid, pIspChData);
        DRV_ISP_WdrClkEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, (u32)u8Val);
        return;
    }
    return;
}

void COMMON_ISP_WdrDeInit(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + uDevId, E_ISP_MODULE_WDR, (void *)0);
        DRV_ISP_WdrSetMloadBuffer(g_stDrvIspHnd + pIspChData->_uIspDevId, 0);
        DRV_ISP_WdrSetLocalSizeEX(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, 0, 0x03, 0x03);
        DRV_ISP_WdrMultipleFrameEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_WDR, (void *)0);
        return;
    }
    return;
}

void COMMON_ISP_WdrUpdate(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    DRV_ISP_HANDLE stDRVISPHANDLE;

    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (((stDRVISPHANDLE != (DRV_ISP_HANDLE)0) && (pIspChData->_u32IspPipeAction & 1)) &&
        (bVal = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid, pIspChData), bVal == 0))
    {
        ISPMID_DBG("Ch:%d FC:%d WDR_1st_frame\n", pIspChData->_uIspChnId, (int)pIspChData->_u64IspFrameCount);
        DRV_ISP_WdrTrigger1stFrame(g_stDrvIspHnd + pIspChData->_uIspDevId);
        return;
    }
    return;
}

void COMMON_ISP_HdrPipeInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if ((stDRVISPHANDLE != (DRV_ISP_HANDLE)0) &&
        (bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID),
         bVal != 0))
    {
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + uDevId, E_ISP_MODULE_RDMA, (void *)0);
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_WDMA, (void *)0);
        DRV_ISP_DMA_RawStorePipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0);
        DRV_ISP_DMA_RawFetchPipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_RDMA, (void *)0);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_WDMA, (void *)0);
        return;
    }
    return;
}

void COMMON_ISP_HdrPipeDeInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + uDevId, E_ISP_MODULE_RDMA, (void *)1);
        DRV_ISP_DMA_DmaDoubleBuffEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, 0);
        bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (bVal == 0)
        {
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_RDMA, (void *)0);
            DRV_ISP_DMA_RawFetchPipeDisable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0);
            DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_RDMA, (void *)0);
        }
        DRV_ISP_DMA_DmaDoubleBuffEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, 0x01);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_RDMA, (void *)1);
        return;
    }
    return;
}

void COMMON_ISP_InsideLdcInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    int s32Val;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if (((stDRVISPHANDLE != (DRV_ISP_HANDLE)0) && (pIspChData->bIsInsideLdcUsed != 0)) &&
        (s32Val = DRV_ISP_InsideLdcInit(g_stDrvIspHnd + uDevId, &pIspChData->stLdcInfo), s32Val != -1))
    {
        u32Val3 = (u32)(pIspChData->_stIspCfgAttr).u16InWidth;
        u32Val = (u32)(pIspChData->_stIspCfgAttr).u16InHeight;
        bVal = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
        u32Val2 = u32Val;
        if (bVal == 0)
        {
            u32Val2 = u32Val3;
            u32Val3 = u32Val;
        }
        (pIspChData->stLdcInfo).u32Width = u32Val2;
        (pIspChData->stLdcInfo).u32Height = u32Val3;
    }
    return;
}

void COMMON_ISP_InsideLdcDeinit(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_InsideLdcDeinit(g_stDrvIspHnd + uDevId, &pIspChData->stLdcInfo);
        return;
    }
    return;
}

















MS_S32 COMMON_ISP_InsideLdcConfig(MS_U32 uDevId, MS_U32 uChnId, MI_ISP_LdcAttr_t stParam)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    CommonIspChData_t *pVal;
    IspInsideLdcParam_t stLdcParam;

    if (uDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        pVal = g_stCommonIspDev[0]._pIspChDatas[uChnId];
        if (pVal != (CommonIspChData_t *)0)
        {
            stLdcParam.u0 = stParam.u32CenterXOffset;
            stLdcParam.v0 = stParam.u32CenterYOffset;
            stLdcParam.alpha = stParam.s32Alpha;
            stLdcParam.beta = stParam.s32Beta;
            stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(pVal->_uIspDevId);
            if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
            {
                CamOsMemcpy(&pVal->stLdcInfo.stParam, &stLdcParam, sizeof(stLdcParam));
                (pVal->stLdcInfo).u32CropLeft = stParam.u32CropLeft;
                (pVal->stLdcInfo).u32CropRight = stParam.u32CropRight;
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
    return;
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
    return;
}

void COMMON_ISP_InsideLdcUpdate(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE handle;

    handle = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (handle != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_InsideLdcConfig(handle, &pIspChData->stLdcInfo);
        return;
    }
    return;
}

void COMMON_ISP_3dnrInit(CommonIspChData_t *pIspChData)
{
    u16 u16Val;
    MS_BOOL bVal;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    u32 u32Val;
    MS_U32 stMSU32;
    Isp3dnrCompressLevel_e stIsp3dnrCompressLevels[3];

    stMSU32 = 0;
    stIsp3dnrCompressLevels[0] = eIsp3DNRCompressLevel_0;
    stIsp3dnrCompressLevels[1] = 0;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
    {
        COMMON_ISP_3dnrGetConfigByLevel(pIspChData->_uIsp3dnrLevel, &stMSU32, stIsp3dnrCompressLevels);
        if ((*(int *)((int)&(pIspChData->stIsp3dnrHistBufPoolInfo).nMiuAddr + 4) != 0 ||
             (int)(pIspChData->stIsp3dnrHistBufPoolInfo).nMiuAddr != 0) &&
            (*(int *)((int)&(pIspChData->stIsp3dnrRefBufPoolInfo).nMiuAddr + 4) != 0 ||
             (int)(pIspChData->stIsp3dnrRefBufPoolInfo).nMiuAddr != 0))
        {
            DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_3DNR, (void *)0);
            DRV_ISP_DnrEngineInit(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, &pIspChData->_stIspDnrCfgAttr);
            bVal = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (bVal == 0x01)
            {
                DRV_ISP_3dnrManualSwingRounderEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, (u8)pIspChData->_u64IspFrameCount & 1);
            }
            else
            {
                DRV_ISP_3dnrAutoSwingRounderEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0x01);
            }
        }
        (pIspChData->_stIspRotCfgAttr).eRotType = pIspChData->_eIspRotationType;
        u16Val = (pIspChData->_stIspDnrCfgAttr).u16InHeight;
        (pIspChData->_stIspRotCfgAttr).u16InWidth = (pIspChData->_stIspDnrCfgAttr).u16InWidth;
        (pIspChData->_stIspRotCfgAttr).u16InHeight = u16Val;
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_ROT, (void *)0);
        DRV_ISP_RotEngineInitEx(pIspChData->_uIspDevId, g_stDrvIspHnd + pIspChData->_uIspDevId,
                                &pIspChData->_stIspRotCfgAttr, &pIspChData->_stIspRotCfgParam);
        u32Val = (pIspChData->_stIspRotCfgParam).u32RotAction;
        if (u32Val & 1)
        {
            (pIspChData->_stIspRotCfgParam).u32RotAction = u32Val & 0xfffffffe;
        }
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_ROT, (void *)0);
        (pIspChData->_stIspMotCfgAttr).bDnrEnable = stMSU32 != 0;
        (pIspChData->_stIspMotCfgAttr).eRotType = pIspChData->_eIspRotationType;
        u16Val = (pIspChData->_stIspDnrCfgAttr).u16InHeight;
        (pIspChData->_stIspMotCfgAttr).u16InWidth = (pIspChData->_stIspDnrCfgAttr).u16InWidth;
        (pIspChData->_stIspMotCfgAttr).u16InHeight = u16Val;
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_TNR, (void *)0);
        bVal = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        DRV_ISP_TnrEngineInit(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->_stIspMotCfgAttr,
                              (pIspChData->_stIspDnrCfgAttr).eCompressLevel, bVal,
                              (u8)pIspChData->_u32IspPipeAction & 0x20);
        if (pIspChData->_u32IspPipeAction & 0x20)
        {
            pIspChData->_u32IspPipeAction = pIspChData->_u32IspPipeAction & 0xffffffdf;
        }
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_TNR, (void *)0);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_3DNR, (void *)0);
    }
    return;
}

void COMMON_ISP_3dnrDeInit(CommonIspChData_t *pIspChData)
{
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(uDevId);
    if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
    {
        DRV_ISP_DnrEngineDeInit(g_stDrvIspHnd + uDevId, 0);
        DRV_ISP_DnrEngineClockEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, 0);
        DRV_ISP_RotEngineDeInit(g_stDrvIspHnd + pIspChData->_uIspDevId);
        DRV_ISP_TnrEngineDeInit(g_stDrvIspHnd + pIspChData->_uIspDevId);
        DRV_ISP_NeEngineDeInit(g_stDrvIspHnd + pIspChData->_uIspDevId);
        return;
    }
    return;
}

void COMMON_ISP_3dnrSoftwareResetAfter1stFrame(CommonIspChData_t *pIspChData)
{
    DRV_ISP_3aStatisticConfig(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->_stIspCfgAttr);
    DRV_ISP_SetAfSource(g_stDrvIspHnd + pIspChData->_uIspDevId, &(pIspChData->_stIspCfgAttr).u8AfSource);
    return;
}

void COMMON_ISP_3dnrEnable(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState)
{
    MS_BOOL bIsFrameMode;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 stMSU32;
    Isp3dnrCompressLevel_e stIsp3dnrCompressLevels[3];

    stMSU32 = 0;
    stIsp3dnrCompressLevels[0] = eIsp3DNRCompressLevel_0;
    stIsp3dnrCompressLevels[1] = 0;
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
    {
        COMMON_ISP_3dnrGetConfigByLevel(pIspChData->_uIsp3dnrLevel, &stMSU32, stIsp3dnrCompressLevels);
        DRV_ISP_DnrEngineClockEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, 0x01);
        if (stMSU32 != 0)
        {
            if (pIspChData->_u32IspPipeAction & 2)
            {
                ISPMID_DBG("Ch:%d FC:%d 3DNR_1st_frame\n", pIspChData->_uIspChnId, (int)pIspChData->_u64IspFrameCount);
                DRV_ISP_DnrEngineTrigger1stFrame(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, stMSU32 != 0);
                DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_TNR, (void *)0);
                bIsFrameMode = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
                DRV_ISP_TnrEngineInit(g_stDrvIspHnd + pIspChData->_uIspDevId, &pIspChData->_stIspMotCfgAttr,
                                      (pIspChData->_stIspDnrCfgAttr).eCompressLevel, bIsFrameMode,
                                      (u8)pIspChData->_u32IspPipeAction & 2);
                DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_TNR, (void *)0);
            }
            else if (pIspChData->_u32IspPipeAction & 4)
            {
                ISPMID_DBG("Ch:%d FC:%d 3DNR_1st_after_frame\n", pIspChData->_uIspChnId, (int)pIspChData->_u64IspFrameCount);
                COMMON_ISP_3dnrSoftwareResetAfter1stFrame(pIspChData);
            }
        }
        DRV_ISP_DnrEngineEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, stMSU32 != 0);
        DRV_ISP_TnrEngineEnable(g_stDrvIspHnd + pIspChData->_uIspDevId, stMSU32 != 0);
        if ((pIspChData->_uIsp3dnrLevel != 0) && (pIspChData->_u32IspPipeAction & 8))
        {
            DRV_ISP_TnrEngineUpdate(g_stDrvIspHnd + pIspChData->_uIspDevId,
                                    (pIspChData->_stIspDnrCfgAttr).eCompressLevel, (u32)pIspChData->_u64IspFrameCount);
        }
    }
    return;
}









void COMMON_ISP_AwbSwitchSourceHdrPipe(CommonIspChData_t *pIspChData)
{
    return;
}

void COMMON_ISP_HistoSwitchSourceHdrPipe(CommonIspChData_t *pIspChData)
{
    return;
}

void COMMON_ISP_AckTie1Cfg(CommonIspChData_t *pIspChData, u32 nPipe, u8 u8AckTieMask)
{
    MS_BOOL enable;

    if (g_nIspDbgSkipFuncFlag & 4)
    {
        return;
    }
    switch (u8AckTieMask)
    {
    case 0:
    case 0x02:
        enable = 0x01;
        break;
    case 0x01:
    case 0x03:
        enable = 0;
        break;
    default:
        goto next;
    }
    HalIspIcpAckTieEnable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, nPipe, enable);
next:
    HalIspIsp2SclEnable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, u8AckTieMask | 1);
    return;
}

void COMMON_ISP_RunModeInit(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    HAL_ISP_HANDLE stHALISPHANDLE;
    u32 Line;
    MS_U32 uDevId;

    uDevId = pIspChData->_uIspDevId;
    stHALISPHANDLE = COMMON_ISP_GetHalHnd(uDevId);
    if (stHALISPHANDLE != (HAL_ISP_HANDLE)0)
    {
        bVal = COMMON_ISP_IsYuv(eCameraPixelFmtDomain_Invalid, pIspChData);
        if (bVal == 0)
        {
            HalIspSenDataType(g_stDrvIspHnd[uDevId].hHalIspHnd, E_ISP_PIPE_0, E_SEN_DATATYPE_BAYER);
        }
        else
        {
            HalIspSenDataType(g_stDrvIspHnd[uDevId].hHalIspHnd, E_ISP_PIPE_0, E_SEN_DATATYPE_YUV);
            HalIspSenYcOrder(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, E_ISP_PIPE_0,
                             (pIspChData->_stIspCfgAttr).eYuvOrder);
        }
        HalIspSenBayerFmt(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, E_ISP_PIPE_0,
                          (pIspChData->_stIspCfgAttr).eSnrBayerID);
        HalIspInputImageResolution(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, E_ISP_PIPE_0,
                                   (pIspChData->_stIspCfgAttr).u16InWidth - 1,
                                   (pIspChData->_stIspCfgAttr).u16InHeight - 1);
        HalIspSetLineCountInt0(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, (pIspChData->_stIspCfgAttr).tCrop.h);
        bVal = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
        if (bVal == 0)
        {
            Line = (pIspChData->_stIspCfgAttr).tCrop.h;
        }
        else
        {
            Line = (pIspChData->_stIspCfgAttr).tCrop.w;
        }
        HalIspSetIspOutputLineCountInt(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, E_ISP_PIPE_0, Line);
        COMMON_ISP_AckTie1Cfg(pIspChData, 0, (pIspChData->_stIspCfgAttr).u8IspAckTie1Mask);
        DRV_ISP_ModulePrepare(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_HDR, (void *)0);
        DRV_ISP_ModuleConfirm(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_HDR, (void *)0);
        return;
    }
    return;
}





void COMMON_ISP_PipeActionUpdate(CommonIspChData_t *pIspChData)
{
    MS_BOOL bVal;
    u32 u32Val;
    u32 u32Val2;
    MS_BOOL bVal2;

    if (pIspChData == (CommonIspChData_t *)0)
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
        pIspChData->_u32IspPipeAction = pIspChData->_u32IspPipeAction | 1;
    }
    else
    {
        bVal2 = (pIspChData->_u32IspPipeAction & 1) != 0;
        if (bVal2)
        {
            pIspChData->_u32IspPipeAction = pIspChData->_u32IspPipeAction & 0xfffffffe;
        }
    }
    u32Val = pIspChData->_u32IspPipeAction;
    if ((u32Val & 1) || (bVal2))
    {
        u32Val2 = u32Val | 2;
    }
    else if (u32Val & 2)
    {
        u32Val2 = (u32Val & 0xfffffffd) | 12;
    }
    else
    {
        if (!(u32Val & 4))
            goto next;
        u32Val2 = u32Val & 0xfffffffb;
    }
    pIspChData->_u32IspPipeAction = u32Val2;
next:
    u32Val = pIspChData->_u32IspPipeAction;
    if (pIspChData->_u64IspFrameCount == 1)
    {
        u32Val2 = u32Val | 0x10;
    }
    else
    {
        if (!(u32Val & 0x10))
        {
            return;
        }
        u32Val2 = u32Val & 0xffffffef;
    }
    pIspChData->_u32IspPipeAction = u32Val2;
    return;
}

int COMMON_ISP_FullConfig(CommonIspChData_t *pIspChData, IspRunState_e eIspRunState)
{
    MS_BOOL bVal;
    MS_BOOL bVal2;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 stMSU32;
    void *pVal;
    u32 u32Val;
    IspRunMode_e eMode;
    u32 u32Val2;
    MS_BOOL bVal3;
    BufPoolHandle Handle;
    BufHandle hBuf;
    ss_miu_addr_t nMiuAddr;

    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId);
    if (stDRVISPHANDLE == (DRV_ISP_HANDLE)0)
    {
        return -1;
    }
    if (eIspRunState == E_ISP_STATE_RUNTIME)
    {
        bVal2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        if ((bVal2 == 0) || (pIspChData->_u32CountSkip3a == 0))
        {
            bVal = true;
        }
        else
        {
            bVal = false;
            pIspChData->_u32CountSkip3a = pIspChData->_u32CountSkip3a - 1;
        }
        bVal3 = true;
        COMMON_ISP_PipeActionUpdate(pIspChData);
    }
    else if (eIspRunState < (E_ISP_STATE_RUNTIME | E_ISP_STATE_INIT))
    {
        if (eIspRunState == E_ISP_STATE_INIT)
        {
            bVal = true;
        next:
            bVal3 = false;
        }
        else
        {
        next2:
            bVal = false;
            bVal3 = false;
        }
    }
    else
    {
        if (0x18 < eIspRunState - E_ISP_STATE_EXEC_SENSOR)
        {
            bVal = false;
            goto next;
        }
        if (!((0x1000101U >> (eIspRunState - E_ISP_STATE_EXEC_SENSOR)) & 1))
            goto next2;
        bVal = true;
        bVal3 = false;
    }
    eMode = pIspChData->_eIspRunMode;
    bVal2 = COMMON_ISP_IsRealtimeMode(eMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (((bVal2 != 0) && (eIspRunState == E_ISP_STATE_INIT)) ||
        ((bVal2 = COMMON_ISP_IsFrameMode(eMode, ~E_MHAL_ISP_INPUT_MODE_INVALID), bVal2 != 0 &&
                                                                                     (eIspRunState == E_ISP_STATE_RUNTIME))))
    {
        DRV_ISP_EnableHwRegShadow(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, 0);
    }
    if (bVal3)
    {
        HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 3, (u16)pIspChData->_uIspChnId);
        bVal2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        if (bVal2 != 0)
        {
            COMMON_ISP_SelectIspPipeSource(pIspChData);
        }
        COMMON_ISP_WdrInit(pIspChData, (pIspChData->stIspWdrBufPoolInfo).nMiuAddr,
                           (pIspChData->stIspWdrSmaBufPoolInfo).nMiuAddr);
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
        {
            COMMON_ISP_InsideLdcOnline(pIspChData);
        }
        COMMON_ISP_WdrUpdate(pIspChData);
        COMMON_ISP_3dnrEnable(pIspChData, eIspRunState);
    next3:
        COMMON_ISP_3aIqConfig(pIspChData);
        COMMON_ISP_AckTie1Cfg(pIspChData, 0, (pIspChData->_stIspCfgAttr).u8IspAckTie1Mask);
        pIspChData->_bIsRunStateExecIspPipe = 0;
        if (bVal)
            goto next4;
    }
    else
    {
        if (pIspChData->_bIsRunStateExecIspPipe != 0)
            goto next3;
        if (!bVal)
            goto next6;
    next4:
        COMMON_ISP_ProcFrameIQ(pIspChData, eIspRunState);
    }
    if (((!bVal3) || (Handle = pIspChData->hIspStatsBufPoolHnd, Handle == (BufPoolHandle)0)) ||
        ((pIspChData->_uIspCtrlFlag & 0x73) == 0))
        goto next6;
    bVal2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
    if ((g_stCommonIspDev[pIspChData->_uIspDevId].bIspSuspendStatus == 0x01) && (bVal2 == 0x01))
    {
        stMSU32 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId);
        if (stMSU32 == 1)
        {
            hBuf = pIspChData->hIspStatsBufWorkingHnd;
        }
        else
        {
        next5:
            hBuf = BufPoolForceGet(Handle);
        }
    }
    else
    {
        if (bVal2 != 0)
            goto next5;
        hBuf = BufPoolGet(Handle);
    }
    pIspChData->hIspStatsBufWorkingHnd = hBuf;
    if (hBuf != (BufHandle)0)
    {
        u32Val2 = pIspChData->_uIspDevId;
        nMiuAddr = BufGetMiuAddr(hBuf);
        pVal = BufGetVirtAddr(hBuf);
        u32Val = BufPoolGetElmSize(pIspChData->hIspStatsBufPoolHnd);
        DRV_ISP_AssignHwStatisticsBuffer(g_stDrvIspHnd + u32Val2, nMiuAddr, pVal, u32Val);
        pVal = BufGetVirtAddr(hBuf);
        u32Val = BufPoolGetElmSize(pIspChData->hIspStatsBufPoolHnd);
        (*g_stCommonIspDev[pIspChData->_uIspDevId]._stIspMemAlloc.flush_cache)(pVal, u32Val);
    }
next6:
    bVal2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
    if (bVal2 == 0)
    {
        if (eIspRunState != E_ISP_STATE_RUNTIME)
        {
            return 0;
        }
    }
    else if (1 < eIspRunState - E_ISP_STATE_INIT)
    {
        return 0;
    }
    HalIspSetDebugFenceID(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 0, (u16)pIspChData->_u64IspFrameCount);
    bVal2 = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
    if ((bVal2 != 0) && (eIspRunState == E_ISP_STATE_INIT))
    {
        DRV_ISP_EnableHwRegShadow(g_stDrvIspHnd + pIspChData->_uIspDevId, 0, 0x01);
    }
    return 0;
}



void COMMON_ISP_3aFrameCntInit(CommonIspChData_t *pIspChData, u32 nSerialCh)
{
    MS_BOOL bVal;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;

    if (pIspChData != (CommonIspChData_t *)0)
    {
        u32Val = (pIspChData->_stIspSnrInfo).nAEGainDelay;
        u32Val4 = (pIspChData->_stIspSnrInfo).nAEShutterDelay;
        u32Val2 = u32Val;
        if (u32Val < u32Val4)
        {
            u32Val2 = u32Val4;
        }
        if (u32Val2 == 0)
        {
            (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffSnrShutter = 0;
            (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffSnrGain = 0;
            u32Val3 = 1;
        }
        else
        {
            u32Val3 = u32Val2 - 1;
            (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffSnrShutter = u32Val2 - u32Val4;
            (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffSnrGain = u32Val2 - u32Val;
        }
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFramePeriodTotal = 3;
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoAe = 7;
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoAwb = 7;
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoAwbPerFrame = 3;
        bVal = pIspChData->_bIspInject3aProc;
        (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffIspGain = u32Val3;
        (pIspChData->stIsp3aFrameCntInfo)._u32FrmCntDiffApplyIq = 1;
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountSetGain = 1;
        if (bVal == 0)
        {
            u32Val3 = 1;
        }
        else
        {
            u32Val3 = 7;
        }
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountDoIq = u32Val3;
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountSetShutter = 1;
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountShadowFrameStart = 2;
        (pIspChData->stIsp3aFrameCntInfo).nIsp3aFrameCountShadowFrameEnd = 2;
        pIspChData->u32ApplyIQFsCnt = 0;
        pIspChData->u32ApplyIQFsLostCnt = 0;
        pIspChData->u32ApplyDGainCnt = 0;
        pIspChData->u32ApplyDGainLostCnt = 0;
        pIspChData->u32MloadProcCnt = 0;
        pIspChData->u32MloadLostCnt = 0;
    }
    return;
}

MS_U32 COMMON_ISP_GetBypassCus3A(u32 nDevId, u32 nCh)
{
    return g_u32IspBypassCus3A[nDevId][nCh];
}

void COMMON_ISP_SetBypassCus3A(MS_U32 nDevId, MS_U32 nCh, MS_U32 u32Mode, MS_BOOL bIsBypass)
{
    MS_U32 stMSU32;

    if (bIsBypass == 0)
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
    return;
}



int COMMON_ISP_GetStatusChnCus3A(u32 nDevId, uint nSerialCh, Cus3AEnable_t *pEn)
{
    CommonIspChData_t *pVal;

    pVal = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
    if ((nSerialCh > 0x1f) || (pVal == (CommonIspChData_t *)0))
    {
        ISPMID_ERR("%s, ch:%u data:NULL\n", __FUNCTION__, nSerialCh);
        return -1;
    }
    if ((pEn == (Cus3AEnable_t *)0) || (!(pVal->_uIspCus3aFlag & 0x10)))
    {
        pEn->bAE = 0;
        if (pEn != (Cus3AEnable_t *)0)
            goto next2;
    next:
        pEn->bAWB = 0;
        if (pEn == (Cus3AEnable_t *)0)
            goto next3;
    }
    else
    {
        pEn->bAE = 0x01;
    next2:
        if (!(pVal->_uIspCus3aFlag & 0x20))
            goto next;
        pEn->bAWB = 0x01;
    }
    if (pVal->_uIspCus3aFlag & 0x40)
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
    u32 u32Val;
    int s32Val;
    MS_U32 stMSU32;
    CommonIspChData_t *pIspChData;

    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
    if (nSerialCh < 0x20)
    {
        if (pIspChData == (CommonIspChData_t *)0)
        {
            u32Val = IspLogGetEn();
            if ((u32Val & 8) == 0)
            {
                return 0;
            }
            CamOsPrintf(KERN_WARNING "Cus3A Ch:[%u], data:%p\n", nSerialCh, 0);
        }
        else
        {
            u32Val = pIspChData->_uIspCus3aFlag;
            if ((((uCus3aFlag & 0x10) == 0) ||
                 (stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nSerialCh), stMSU32 & 1)) ||
                (!(pIspChData->_uIspCtrlFlag & 0x10)))
            {
                u32Val &= 0xffffffef;
            }
            else
            {
                u32Val |= 0x10;
            }
            pIspChData->_uIspCus3aFlag = u32Val;
            if (((uCus3aFlag & 0x20) &&
                 (stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nSerialCh), !(stMSU32 & 2))) &&
                (pIspChData->_uIspCtrlFlag & 0x20))
            {
                u32Val |= 0x20;
            }
            else
            {
                u32Val &= 0xffffffdf;
            }
            pIspChData->_uIspCus3aFlag = u32Val;
            if (((uCus3aFlag & 0x40) &&
                 (stMSU32 = COMMON_ISP_GetBypassCus3A(nDevId, nSerialCh), !(stMSU32 & 4))) &&
                (pIspChData->_uIspCtrlFlag & 0x40))
            {
                u32Val |= 0x40;
            }
            else
            {
                u32Val &= 0xffffffbf;
            }
            pIspChData->_uIspCus3aFlag = u32Val & 0xfffffeff;
            COMMON_ISP_3aFrameCntInit(pIspChData, nSerialCh);
        }
        s32Val = 0;
    }
    else
    {
        ISPMID_ERR("%s, ch:%u out-of-range!\n", __FUNCTION__, nSerialCh);
        s32Val = -1;
    }
    return s32Val;
}

int COMMON_ISP_EnableCus3A(u32 nDevId, uint nSerialCh, Cus3AEnable_t *pEn)
{
    u32 u32Val;
    MS_U32 stMSU32;
    u32 uCus3aFlag;

    if ((nDevId != 0) || (nSerialCh > 0x1f))
    {
        ISPMID_ERR("[%s] nDevId[%d] or ch[%d] out-of-range!\n", __FUNCTION__, nDevId, nSerialCh);
        return -1;
    }
    u32Val = g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh];
    if (((pEn == (Cus3AEnable_t *)0) || (pEn->bAE == 0)) ||
        (stMSU32 = COMMON_ISP_GetBypassCus3A(0, nSerialCh), stMSU32 & 1))
    {
        g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] = u32Val & 0xffffffef;
        if (pEn != (Cus3AEnable_t *)0)
            goto next2;
    next:
        g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] =
            g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] & 0xffffffdf;
        if (pEn != (Cus3AEnable_t *)0)
            goto next3;
    }
    else
    {
        g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh] = u32Val | 0x10;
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
    if ((pEn != (Cus3AEnable_t *)0))
    {
        ISPMID_INFO(KERN_WARNING "[%d][%d] AE=%d, AWB=%d, AF=%d, nFlagCus3A = 0x%02X\n", 0, nSerialCh, (u32)pEn->bAE, (u32)pEn->bAWB, (u32)pEn->bAF, g_stCommonIspDev[0]._uIspCus3aFlags[nSerialCh]);
    }
    return 0;
}

int COMMON_ISP_EnableChnInject3aProc(u32 nDevId, u32 nSerialCh, MS_BOOL bInject3aEn)
{
    u32 u32Val;
    int s32Val;
    CommonIspChData_t *pIspChData;

    pIspChData = g_stCommonIspDev[nDevId]._pIspChDatas[nSerialCh];
    if ((nDevId == 0) && (nSerialCh < 0x20))
    {
        if (pIspChData == (CommonIspChData_t *)0)
        {
            u32Val = IspLogGetEn();
            s32Val = 0;
            if ((u32Val & 8) != 0)
            {
                CamOsPrintf(KERN_WARNING "Channel is invalid, nDevId[%d]Ch[%d], data:%p\n", 0, nSerialCh, 0);
                s32Val = 0;
            }
        }
        else
        {
            pIspChData->_bIspInject3aProc = bInject3aEn;
            COMMON_ISP_3aFrameCntInit(pIspChData, nSerialCh);
            s32Val = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] nDevId[%d] or ch[%d] out-of-range!\n", __FUNCTION__, nDevId, nSerialCh);
        s32Val = -1;
    }
    return s32Val;
}

int COMMON_ISP_EnableInject3aProcs(u32 nDevId, u32 nSerialCh, CusInject3AEnable_t *pEn)
{
    u32 u32Val;
    int s32Val;
    MS_BOOL bInject3aEn;

    if ((nDevId == 0) && (nSerialCh < 0x20))
    {
        bInject3aEn = 0;
        if ((pEn != (CusInject3AEnable_t *)0) && (bInject3aEn = 0, pEn->bInject3A != 0))
        {
            bInject3aEn = 0x01;
        }
        g_stCommonIspDev[0]._bIspInject3aProcs[nSerialCh] = bInject3aEn;
        COMMON_ISP_EnableChnInject3aProc(0, nSerialCh, bInject3aEn);
        u32Val = IspLogGetEn();
        s32Val = 0;
        if ((u32Val & 1) != 0)
        {
            CamOsPrintf("[%d][%d] bInject3AEn = %d\n", 0, nSerialCh,
                        (u32)g_stCommonIspDev[0]._bIspInject3aProcs[nSerialCh]);
            s32Val = 0;
        }
    }
    else
    {
        ISPMID_ERR("[%s] nDevId[%d] or ch[%d] out-of-range!\n", __FUNCTION__, nDevId, nSerialCh);
        s32Val = -1;
    }
    return s32Val;
}

int COMMON_ISP_Cus3aTriggerEvent(u32 nDevId, u32 nSerialCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    u32 u32Val;
    char *szFmt;
    u32 u32Val2;
    u32 u32Val3;

    u32Val2 = nDevId;
    u32Val3 = nSerialCh;
    if ((nDevId == 0) && (nSerialCh < 0x20))
    {
        if (g_stCommonIspDev[0]._pIspChDatas[nSerialCh] != (CommonIspChData_t *)0)
        {
            u32Val2 = nSerialCh;
            COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(g_stCommonIspDev[0]._pIspChDatas[nSerialCh], eType, bEn);
            u32Val = IspLogGetEn();
            if ((u32Val & 8) != 0)
            {
                CamOsPrintf(KERN_WARNING "[%d][%d] Trigger Algo Event, type: %u en: %d\n", 0, nSerialCh, eType, (u32)bEn);
                return 0;
            }
            return 0;
        }
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return -1;
        }
        szFmt = "[%s] nDev:%u, nCh:%u channel data not exist!\n";
        nDevId = 0;
    }
    else
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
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
    static const u8 au8Domain[5] = {eCameraPixelFmtDomain_Bayer8BPP, eCameraPixelFmtDomain_Bayer10BPP, eCameraPixelFmtDomain_Bayer12BPP, eCameraPixelFmtDomain_Bayer16BPP, eCameraPixelFmtDomain_Bayer16BPP};
    CameraPixelFmtDomain_e CVar1;

    if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        CVar1 = eCameraPixelFmtDomain_NV12;
    next:
        if (u32DmaFbcEn == 0)
        {
            return CVar1;
        }
        if (eInputMode == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE)
            goto next3;
    }
    else
    {
        if (eFmt < E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
        {
            if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
            next2:
                CVar1 = eCameraPixelFmtDomain_YUYV;
                goto next;
            }
        }
        else if (eFmt - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3)
            goto next2;
        if (eFmt - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE < 0x3c)
        {
            if (eDataPrecision - E_MI_SYS_DATA_PRECISION_10BPP < 4)
            {
                CVar1 = (CameraPixelFmtDomain_e)au8Domain[eDataPrecision];
            }
            else
            {
                CVar1 = eCameraPixelFmtDomain_Bayer8BPP;
            }
            goto next;
        }
        if (u32DmaFbcEn == 0)
        {
            return eCameraPixelFmtDomain_Bayer16BPP;
        }
        CVar1 = eCameraPixelFmtDomain_BayerFbc12;
        if (eInputMode == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE)
        {
            return eCameraPixelFmtDomain_BayerFbc12;
        }
    }
    if (eInputMode != E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DSP_MODE)
    {
        return CVar1;
    }
next3:
    if ((u32)(CVar1 + eCameraPixelFmtDomain_Invalid) < 2)
    {
        CVar1 = eCameraPixelFmtDomain_BayerFbc12;
    }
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
        if ((pSwapYC != (MS_BOOL *)0) && (pSwapUV != (MS_BOOL *)0))
        {
            *pSwapYC = 0x01;
            *pSwapUV = 0x01;
        }
        return E_CAMERA_YUV422_YVYU;
    }
    if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        if ((pSwapYC != (MS_BOOL *)0) && (pSwapUV != (MS_BOOL *)0))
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
            if ((pSwapYC != (MS_BOOL *)0) && (pSwapUV != (MS_BOOL *)0))
            {
                *pSwapYC = 0;
                *pSwapUV = 0;
            }
            return E_CAMERA_YUV422_UYVY;
        }
        stCameraYuvOrdere = E_CAMERA_YUV422_YUYV;
        if (pSwapYC != (MS_BOOL *)0)
        {
            if (pSwapUV != (MS_BOOL *)0)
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

void COMMON_ISP_3aIqCreate(CommonIspChData_t *pIspChData, IspAlgoInputHandle *pAlgoInputHandle)
{
    u32 u32Mod0;
    AeHandle stAeHandle;
    AwbHandle stAwbHandle;
    IqCfgHandle stIqCfgHandle;
    u32 u32Val;
    IqInfo_t *dest;
    int s32Val;
    IQDEBUG_t *dest_00;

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

    if ((pIspChData->tAe).hAe == (AeHandle)0)
    {
        stAeHandle = DrvAeInit((ISP_CFG_BUF_HANDLE)0, (AeInitParam_t *)0, (AeInput_t *)0,
                               (AeOutput_t *)0);
        (pIspChData->tAe).hAe = stAeHandle;
    }
    if ((pIspChData->tAwb).hAwb == (AwbHandle)0)
    {
        stAwbHandle = DrvAwbInit((ISP_CFG_BUF_HANDLE)0, (AwbInput_t *)0, (AwbOutput_t *)0);
        (pIspChData->tAwb).hAwb = stAwbHandle;
    }
    dest_00 = &pIspChData->tIq[0].tIqDbg;
    CamOsMemcpy(dest_00, (void *)&tIqDbgDefault, 0x98);
    (pAlgoInputHandle->iq).nSize = 0xa8;
    (pAlgoInputHandle->iq).nTotalGain = 0x400;
    (pAlgoInputHandle->iq).nShutter = 0x8235;
    (pAlgoInputHandle->iq).nIspGain = 0x400;
    (pAlgoInputHandle->iq).nIspGainHDR = 0x400;
    (pAlgoInputHandle->iq).nAwbGx1024 = 0x400;
    (pAlgoInputHandle->iq).nAwbBx1024 = 0x400;
    (pAlgoInputHandle->iq).nChipTemp = 0x24;
    (pAlgoInputHandle->iq).nSensorTemp = 0x24;
    (pAlgoInputHandle->iq).nWdrRatiox1024 = 0x400;
    (pAlgoInputHandle->iq).nColorTemp = 0x16a8;
    (pAlgoInputHandle->iq).nAwbRx1024 = 0x400;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[8] = 0x400;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[0] = 0x400;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[1] = 0;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[2] = 0;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[3] = 0;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[4] = 0x400;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[5] = 0;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[6] = 0;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCM[7] = 0;
    (pAlgoInputHandle->iq).nIrindex = 0;
    (pAlgoInputHandle->iq).nCropSizeW = 0x780;
    (pAlgoInputHandle->iq).tAvgs = (ISPAESample_t *)0;
    (pAlgoInputHandle->iq).nCropSizeH = 0x438;
    (pAlgoInputHandle->iq).nAvgBlkX = 0x10;
    (pAlgoInputHandle->iq).nAvgBlkY = 0x10;
    (pAlgoInputHandle->iq).pHdrStats = (ISP_HDR_STATS *)0;
    (pAlgoInputHandle->iq).nMultiLS_CaliCCMUpdate = MS_FALSE;
    (pAlgoInputHandle->iq).pNE0 = &pIspChData->IqNE0;
    (pAlgoInputHandle->iq).tIQDebug = dest_00;
    (pAlgoInputHandle->iq).pDefog = &pIspChData->Defog;
    (pAlgoInputHandle->iq).pHDRDyn = &pIspChData->stIspIqHdr;
    (pAlgoInputHandle->iq).nMode = IQ_MODE_NORMAL;
    if (pIspChData->tIq[0].hIq == (IqCfgHandle)0)
    {
        stIqCfgHandle = IqInit(pIspChData->_pIsp3aCfgBufHnd, &pAlgoInputHandle->iq, &pIspChData->tIq[0].tIqOutput);
        pIspChData->tIq[0].hIq = stIqCfgHandle;
    }
    CamOsMemset(&pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tIsp.Shd.wbg, 0, 0x2c);
    u32Val = pIspChData->_uIspIqActIndex;
    pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.wbg.r_gain =
        (u32)(pIspChData->tAwb).tAwbOutput.tGain.nRgain;
    pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.wbg.gr_gain =
        (u32)(pIspChData->tAwb).tAwbOutput.tGain.nGrgain;
    pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.wbg.gb_gain =
        (u32)(pIspChData->tAwb).tAwbOutput.tGain.nGbgain;
    pIspChData->tIq[u32Val].tIqOutput.tIsp.Shd.wbg.b_gain =
        (u32)(pIspChData->tAwb).tAwbOutput.tGain.nBgain;
    u32Mod0 = (u32)(u32Val + 1) % (u32)(3);
    s32Val = u32Mod0;
    do
    {
        dest = pIspChData->tIq + s32Val;
        s32Val++;
        CamOsMemcpy(dest, pIspChData->tIq + pIspChData->_uIspIqActIndex, 0x7f10);
    } while (s32Val != 3);
    return;
}




void COMMON_ISP_InitChnSensor(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId)
{
    MS_BOOL bVal;
    MS_U32 stMSU32;
    MI_S32 stS32;
    int s32Val;
    u32 u32Val;
    SensorBayerID_e stSensorBayerIDe;
    SensorDataPrec_e stSensorDataPrece;
    SensorBayerID_e stSensorBayerIDes[13];

    if ((pstCommonIspChnRes != (MI_ISP_IMPL_SubChnRes_t *)0) &&
        (pIspChData != (CommonIspChData_t *)0))
    {
        stMSU32 = COMMON_ISP_MHalSensorBindIdToIspSensorBindId((pstCommonIspChnRes->stMhalIspInputCfg).eSensorBind);
        pIspChData->_uIspSensorBindId = stMSU32;
        u32Val = (pstCommonIspChnRes->stMhalIspInputCfg).eBindWdma - E_MHAL_VPE_BIND_WDMA0;
        if (u32Val > 0x1f)
        {
            u32Val = -1;
        }
        pIspChData->_uIspWdmaBindId = u32Val;
        bVal = COMMON_ISP_SensorBindExist(stMSU32);
        if (bVal == 0)
        {
            u32Val = -1;
        }
        else
        {
            u32Val = pIspChData->_uIspWdmaBindId;
        }
        pIspChData->_uIspWdmaBindId = u32Val;
        ISPMID_DBG("[%s] DevId=%d, ChnId=%d, SensorBindId=0x%x, WdmaBindId=0x%x\n", __FUNCTION__, pIspChData->_uIspDevId, pIspChData->_uIspChnId, pIspChData->_uIspSensorBindId, pIspChData->_uIspWdmaBindId);
        stMSU32 = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
        pIspChData->_u32IspSnrMinGainInfo = 0;
        pIspChData->_u32IspSnrMaxGainInfo = 0;
        (pIspChData->_stIspSnrShutterInfo).length = 0;
        (pIspChData->_stIspSnrShutterInfo).max = 0x13de4355;
        pIspChData->_u32IspSnrFpsInfo = 0x1e;
        (pIspChData->_stIspSnrShutterInfo).min = 0x775c;
        (pIspChData->_stIspSnrShutterInfo).step = 0x775c;
        if ((stMSU32 == -1) ||
            (bVal = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId), bVal == 0))
        {
            CamOsMemset(&pIspChData->_stIspSnrInfo, 0, 0x90);
            HalIspIsp12SclEnable(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd, 0);
            ISPMID_DBG("[%s] Line:%d, DrvSensorGetXXX NG! nVifCh = %d\n", __FUNCTION__, 0x16ec, stMSU32);
        }
        else
        {
            stS32 = (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn)(stMSU32, &pIspChData->_stIspSnrInfo);
            if (((stS32 != 0) ||
                 (s32Val = COMMON_ISP_GetSensorFPS(pIspChData->_uIspSensorBindId, &pIspChData->_u32IspSnrFpsInfo),
                  s32Val != 1)))
            {
                ISPMID_DBG("[%s] Line:%d, DrvSensorGetXXX FAIL! nVifCh = %d\n", __FUNCTION__, 0x16cf, stMSU32);
            }
            (pIspChData->_stIspSnrShutterInfo).min = (pIspChData->_stIspSnrInfo).u32AEShutter_min;
            (pIspChData->_stIspSnrShutterInfo).max = (pIspChData->_stIspSnrInfo).u32AEShutter_max;
            (pIspChData->_stIspSnrShutterInfo).step = (pIspChData->_stIspSnrInfo).u32AEShutter_step;
            pIspChData->_u32IspSnrMinGainInfo = (pIspChData->_stIspSnrInfo).u32AEGain_min;
            pIspChData->_u32IspSnrMaxGainInfo = (pIspChData->_stIspSnrInfo).u32AEGain_max;
            ISPMID_DBG("SrInfo: PadId=%d, W=%d, H=%d, MaxF=%d, MinF=%d\n", (pIspChData->_stIspSnrInfo).nSNRPadID, (pIspChData->_stIspSnrInfo).nWidth, (pIspChData->_stIspSnrInfo).nHeight, (pIspChData->_stIspSnrInfo).nMaxFps, (pIspChData->_stIspSnrInfo).nMinFps);
            ISPMID_DBG("SrInfo: Bayer=%d, RgbIr=%d, DataPre=%d, Shutter=%d, Gain=%d, CGain=%d\n", (pIspChData->_stIspSnrInfo).eBayerID, (pIspChData->_stIspSnrInfo).eRGBIRID, (pIspChData->_stIspSnrInfo).eDataPrec, (pIspChData->_stIspSnrInfo).u32ShutterUs, (pIspChData->_stIspSnrInfo).u32SensorGainX1024, (pIspChData->_stIspSnrInfo).u32CompGain);
            ISPMID_DBG("SrInfo: YuvOrder=%d, RgbOrYuv=%d\n", (pIspChData->_stIspSnrInfo).eYuvOder, (u32)(pIspChData->_stIspSnrInfo).u8RgbOrYuv);
            ISPMID_DBG("Shutter: Length=%d, Max=%d, Min=%d, Step=%d\n", (pIspChData->_stIspSnrShutterInfo).length, (pIspChData->_stIspSnrShutterInfo).max, (pIspChData->_stIspSnrShutterInfo).min, (pIspChData->_stIspSnrShutterInfo).step);
            ISPMID_DBG("Ae: Min=%d, Max=%d, Fps=%d, uIspVifCh=%d\n", pIspChData->_u32IspSnrMinGainInfo, pIspChData->_u32IspSnrMaxGainInfo, pIspChData->_u32IspSnrFpsInfo, stMSU32);
        }
        (pIspChData->_stIspSnrInfo).nMaxFps = 0x1e;
        (pIspChData->_stIspSnrInfo).nMinFps = 5;
        (pIspChData->_stIspSnrInfo).nWidth = u32InWidth;
        (pIspChData->_stIspSnrInfo).nHeight = u32InHeight;
        stSensorBayerIDes[0] = E_SENSOR_BAYER_RG;
        stSensorBayerIDes[1] = 1;
        stSensorBayerIDes[2] = 2;
        stSensorBayerIDes[3] = 3;
        stSensorBayerIDes[4] = 2;
        stSensorBayerIDes[5] = 3;
        stSensorBayerIDes[6] = 2;
        stSensorBayerIDes[7] = 3;
        stSensorBayerIDes[8] = 1;
        stSensorBayerIDes[9] = 0;
        stSensorBayerIDes[10] = 1;
        stSensorBayerIDes[11] = 0;
        if (eBayerId == eCamerBayerID_Invalid)
        {
            stSensorBayerIDe = E_SENSOR_BAYER_RG;
        }
        else
        {
            stSensorBayerIDe = stSensorBayerIDes[eBayerId];
        }
        (pIspChData->_stIspSnrInfo).eBayerID = stSensorBayerIDe;
        switch (ePixelFmtDomain)
        {
        case eCameraPixelFmtDomain_Bayer8BPP:
            stSensorDataPrece = E_SENSOR_FMT_RGB_BAYER8;
            break;
        case eCameraPixelFmtDomain_Bayer10BPP:
            stSensorDataPrece = E_SENSOR_FMT_RGB_BAYER10;
            break;
        case eCameraPixelFmtDomain_Bayer12BPP:
        case eCameraPixelFmtDomain_BayerFbc12:
            stSensorDataPrece = E_SENSOR_FMT_RGB_BAYER12;
            break;
        case eCameraPixelFmtDomain_Bayer16BPP:
            stSensorDataPrece = E_SENSOR_FMT_RGB_BAYER16;
            break;
        default:
            goto next;
        }
        (pIspChData->_stIspSnrInfo).eDataPrec = stSensorDataPrece;
    }
next:
    return;
}

int COMMON_ISP_InitChnFmt(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId, CameraYuvOrder_e eYuvOrder, MS_U32 u32AllocFailStatus, MS_BOOL bOthersOpened)
{
    MS_BOOL bVal;
    u32 u32Val;
    MI_U32 stU32;
    MHalIspTopInputMode_e stMHalIspTopInputModee;
    IspRunMode_e stIspRunModee;
    MI_ISP_HDRType_e stISPHDRTypee;
    int s32Val;
    MS_U32 nDevId;
    MS_U32 nCh;

    nDevId = pstCommonIspChnRes->u32MhalDevId;
    nCh = pstCommonIspChnRes->u32MhalChnId;
    pIspChData->_u64IspFrameCount = g_stCommonIspDev[nDevId]._bIspInject3aProcs[nCh] != 0;
    bVal = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR, (pstCommonIspChnRes->stMhalIspInputCfg).eInput);
    if (bVal != 0)
    {
        pIspChData->_u64IspFrameCount = (u32)(bOthersOpened == 0);
    }
    stMHalIspTopInputModee = (pstCommonIspChnRes->stMhalIspInputCfg).eInput;
    if (stMHalIspTopInputModee == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE)
    {
        stISPHDRTypee = (pstCommonIspChnRes->stMhalIspInputCfg).stHdrCfg.eHDRMode;
        if ((stISPHDRTypee == E_MI_ISP_HDR_TYPE_OFF) || (stISPHDRTypee == E_MI_ISP_HDR_TYPE_COMP))
        {
            stIspRunModee = eIspRunMode_FrameModeNoHDR;
        }
        else
        {
            stIspRunModee = eIspRunMode_FrameModeHDR;
        }
    next:
        pIspChData->_eIspRunMode = stIspRunModee;
    next2:
        s32Val = 0;
    }
    else
    {
        s32Val = 0;
        if (stMHalIspTopInputModee == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
        {
            stISPHDRTypee = (pstCommonIspChnRes->stMhalIspInputCfg).stHdrCfg.eHDRMode;
            switch (stISPHDRTypee)
            {
            case E_MI_ISP_HDR_TYPE_OFF:
            case E_MI_ISP_HDR_TYPE_COMP:
                pIspChData->_eIspRunMode = eIspRunMode_RealTimeModeNoHDR;
                goto next2;
            case E_MI_ISP_HDR_TYPE_VC:
            case E_MI_ISP_HDR_TYPE_DOL:
            case E_MI_ISP_HDR_TYPE_LI:
            case E_MI_ISP_HDR_TYPE_DCG:
                stIspRunModee = eIspRunMode_RealTimeModeHDR;
                goto next;
            default:
                pIspChData->_eIspRunMode = eIspRunMode_RealTimeModeNoHDR;
                ISPMID_ERR("HDR mode %d not supported.\n", (pstCommonIspChnRes->stMhalIspInputCfg).stHdrCfg.eHDRMode);
            }
        }
        else
        {
            if (stMHalIspTopInputModee == E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE)
            {
                pIspChData->_eIspRunMode = eIspRunMode_FrameModeYuv;
                goto next3;
            }
            pIspChData->_eIspRunMode = eIspRunMode_RealTimeModeNoHDR;
        }
        s32Val = 0xff;
    }
next3:
    (pIspChData->stHdrCfg).eHDRMode = (pstCommonIspChnRes->stMhalIspInputCfg).stHdrCfg.eHDRMode;
    pIspChData->_uIsp3dnrLevel = (pstCommonIspChnRes->stMhalIspInputCfg).u323DNRLevel;
    u32Val = pIspChData->_u32IspPipeAction;
    pIspChData->_u32IspPipeAction = u32Val | 0x22;
    pIspChData->_eIspRotationType = (pstCommonIspChnRes->stMhalIspRotCfg).enRotType;
    pIspChData->_u32IspRotationMaxFps = (pstCommonIspChnRes->stMhalIspRotCfg).u32MaxFps;
    pIspChData->_bIspRotationExtraEn = (MS_BOOL)(pstCommonIspChnRes->stMhalIspRotCfg).u32ExtraEn;
    (pIspChData->_stIspRotCfgParam).u32RotAction = (pIspChData->_stIspRotCfgParam).u32RotAction | 1;
    pIspChData->_eIspOpenPixelFmtDomain = ePixelFmtDomain;
    pIspChData->_eIspOpenBayerId = eBayerId;
    pIspChData->_eIspOpenYuvOrder = eYuvOrder;
    pIspChData->_u32CountSkip3a = 3;
    pIspChData->_bIsRunStateExecIspPipe = 0;
    pIspChData->_u32IspPipeAction = u32Val | 0x33;
    if ((int)g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] < 0)
    {
        u32Val = g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] & 0x7fffffff;
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = u32Val;
    }
    else
    {
        u32Val = pIspChData->_uIspCtrlFlag;
    }
    bVal = COMMON_ISP_IsYuv(ePixelFmtDomain, pIspChData);
    stU32 = (pIspChData->_stIspSnrInfo).nAEShutterDelay;
    if (bVal != 0)
    {
        u32Val = 0;
    }
    pIspChData->_uIspCtrlFlag = u32Val;
    if (stU32 == 0)
    {
        pIspChData->_uIspCtrlFlag = u32Val & 0xffffffef;
    }
    bVal = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
    if ((bVal == 0) && (g_stCommonIspDev[nDevId]._bIspInject3aProcs[nCh] == 0))
    {
        pIspChData->_uIspCtrlFlag = pIspChData->_uIspCtrlFlag & 0xffffff8f;
    }
    if ((int)(pstCommonIspChnRes->stMhalIspInputCfg).eSensorBind < 0)
    {
        pIspChData->_uIspCtrlFlag = pIspChData->_uIspCtrlFlag | 0x70;
    }
    bVal = COMMON_ISP_IsYuv(ePixelFmtDomain, pIspChData);
    COMMON_ISP_SetBypassCus3A(nDevId, nCh, 7, bVal);
    bVal = COMMON_ISP_IsYuv(ePixelFmtDomain, pIspChData);
    if (bVal != 0)
    {
        g_stCommonIspDev[nDevId]._uIspCus3aFlags[nCh] = 0;
    }
    if ((u32AllocFailStatus & 0x800) != 0)
    {
        u32Val = pIspChData->_uIspCtrlFlag & 0xffffff8f;
        pIspChData->_uIspCtrlFlag = u32Val;
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = u32Val | 0x80000000;
    }
    if ((u32AllocFailStatus & 0x400) != 0)
    {
        u32Val = pIspChData->_uIspCtrlFlag & 0xfffffff3;
        pIspChData->_uIspCtrlFlag = u32Val;
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = u32Val | 0x80000000;
    }
    if ((u32AllocFailStatus & 0x20) != 0)
    {
        u32Val = pIspChData->_uIspCtrlFlag;
        pIspChData->_uIspCtrlFlag = u32Val | 0x100;
        g_stCommonIspDev[nDevId]._uIspCtrlFlags[nCh] = u32Val | 0x80000100;
    }
    if ((u32AllocFailStatus & 4) != 0)
    {
        pIspChData->_eIspRotationType = eIspRotationType_0;
    }
    if ((u32AllocFailStatus & 0x10) != 0)
    {
        pIspChData->_uIsp3dnrLevel = 0;
    }
    if ((u32AllocFailStatus & 2) != 0)
    {
        pIspChData->_eIspRunMode = eIspRunMode_RealTimeModeNoHDR;
        (pIspChData->stHdrCfg).eHDRMode = eIspHdrType_OFF;
    }
    return s32Val;
}

int COMMON_ISP_InitIspAttr(MI_ISP_IMPL_SubChnRes_t *pstCommonIspChnRes, CommonIspChData_t *pIspChData, MS_U32 u32InWidth, MS_U32 u32InHeight, CameraPixelFmtDomain_e ePixelFmtDomain, CameraBayerID_e eBayerId, CameraYuvOrder_e eYuvOrder, MS_U32 u32AllocFailStatus)
{
    Isp3aSource_t *pVal;
    Isp3aSource_t *pVal2;
    MS_BOOL bVal;
    u32 u32Val;
    u32 u32Val2;
    SEN_RGBIR stSENRGBIR;
    u32 u32Val3;
    IspAfSubWin_t *pVal3;
    ISP_DATAPRECISION stISPDATAPRECISION;
    RECT_t *src;

    static const IspSensorBayer_t atSensorBayer[12] = {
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

    CamOsMemset(&pIspChData->_stIspCfgAttr, 0, 0x2b4);
    if (eBayerId == eCamerBayerID_Invalid)
    {
        (pIspChData->_stIspCfgAttr).eSnrBayerID = BAYER_RG;
        stSENRGBIR = RGBIR_NONE;
    }
    else
    {
        (pIspChData->_stIspCfgAttr).eSnrBayerID = atSensorBayer[eBayerId].eBayerId;
        stSENRGBIR = atSensorBayer[eBayerId].eRgbIrId;
    }
    (pIspChData->_stIspCfgAttr).eSnrRgbIrId = stSENRGBIR;
    (pIspChData->_stIspCfgAttr).eYuvOrder =
        (u32)((eYuvOrder & ~E_CAMERA_YUV422_YVYU) == E_CAMERA_YUV422_YUYV);
    switch (ePixelFmtDomain)
    {
    case eCameraPixelFmtDomain_Bayer8BPP:
        stISPDATAPRECISION = ISP_DATAPRECISION_8;
        break;
    case eCameraPixelFmtDomain_Bayer10BPP:
        stISPDATAPRECISION = ISP_DATAPRECISION_10;
        break;
    case eCameraPixelFmtDomain_Bayer12BPP:
        stISPDATAPRECISION = ISP_DATAPRECISION_12;
        break;
    case eCameraPixelFmtDomain_Bayer16BPP:
    case eCameraPixelFmtDomain_YUYV:
    case eCameraPixelFmtDomain_NV12:
        stISPDATAPRECISION = ISP_DATAPRECISION_16;
        break;
    case eCameraPixelFmtDomain_BayerFbc12:
        stISPDATAPRECISION = ISP_DATAPRECISION_FBC_12;
        break;
    default:
        goto next;
    }
    (pIspChData->_stIspCfgAttr).eIspDataPrecision = stISPDATAPRECISION;
next:
    bVal = COMMON_ISP_IsRotMode(pIspChData->_eIspRotationType);
    if (bVal == 0)
    {
        (pIspChData->_stIspCfgAttr).tCrop.x = 0;
        (pIspChData->_stIspCfgAttr).tCrop.y = 0;
        (pIspChData->_stIspCfgAttr).tCrop.h = u32InHeight;
        (pIspChData->_stIspCfgAttr).tCrop.w = u32InWidth;
        (pIspChData->_stIspCfgAttr).u16IQWidth = (u16)u32InWidth;
        (pIspChData->_stIspCfgAttr).u16IQHeight = (u16)u32InHeight;
    }
    else
    {
        (pIspChData->_stIspCfgAttr).tCrop.h = u32InHeight;
        (pIspChData->_stIspCfgAttr).tCrop.w = u32InWidth;
        (pIspChData->_stIspCfgAttr).tCrop.x = 0;
        (pIspChData->_stIspCfgAttr).tCrop.y = 0;
        (pIspChData->_stIspCfgAttr).u16IQWidth = (u16)u32InHeight;
        (pIspChData->_stIspCfgAttr).u16IQHeight = (u16)u32InWidth;
    }
    src = &(pIspChData->_stIspCfgAttr).tCrop;
    (pIspChData->_stIspCfgAttr).u16InWidth = (u16)(pIspChData->_stIspSnrInfo).nWidth;
    (pIspChData->_stIspCfgAttr).u16InHeight = (u16)(pIspChData->_stIspSnrInfo).nHeight;
    (pIspChData->_stIspCfgAttr).u16PdafMode =
        (u16)(pstCommonIspChnRes->stMhalIspInputCfg).u32RdmaHwStartOffsetX;
    (pIspChData->_stIspCfgAttr).u8IspAckTie1Mask =
        (pstCommonIspChnRes->stMhalIspInputCfg).u8ForceIspAckTieMask;
    bVal = COMMON_ISP_IsYuv(ePixelFmtDomain, pIspChData);
    (pIspChData->_stIspCfgAttr)._bIsDomainYUV = bVal;
    CamOsMemcpy(&(pIspChData->_stIspCfgAttr).tAeWinCrop, src, 0x10);
    CamOsMemcpy(&(pIspChData->_stIspCfgAttr).tAwbWinCrop, src, 0x10);
    u32Val3 = pIspChData->_uIspCtrlFlag;
    (pIspChData->_stIspCfgAttr).bAeEnable = (u8)((u32Val3 << 0x1b) >> 0x1f);
    (pIspChData->_stIspCfgAttr).bAwbEnable = (u8)((u32Val3 << 0x1a) >> 0x1f);
    (pIspChData->_stIspCfgAttr).bAfEnable = (u8)((u32Val3 << 0x19) >> 0x1f);
    ISPMID_DBG("[%s] Ae:%d, Awb:%d, Af:%d\n", __FUNCTION__, (u32)(pIspChData->_stIspCfgAttr).bAeEnable, (u32)(pIspChData->_stIspCfgAttr).bAwbEnable, (u32)(pIspChData->_stIspCfgAttr).bAfEnable);
    ISPMID_INFO(KERN_WARNING "In(%d, %d), Crop(%d, %d), IQ(%d, %d), ROT=%d\n", (u32)(pIspChData->_stIspCfgAttr).u16InWidth, (u32)(pIspChData->_stIspCfgAttr).u16InHeight, (pIspChData->_stIspCfgAttr).tCrop.w, (pIspChData->_stIspCfgAttr).tCrop.h, (u32)(pIspChData->_stIspCfgAttr).u16IQWidth, (u32)(pIspChData->_stIspCfgAttr).u16IQHeight, pIspChData->_eIspRotationType);
    CamOsMemset(&(pIspChData->_stIspCfgAttr).tAeWin, 0, 12);
    (pIspChData->_stIspCfgAttr).tAeWin.u2BlkNum_x = 0x20;
    (pIspChData->_stIspCfgAttr).tAeWin.u2BlkNum_y = 0x20;
    CamOsMemset(&(pIspChData->_stIspCfgAttr).tAwbWin, 0, 14);
    (pIspChData->_stIspCfgAttr).tAwbWin.u2BlkNum_x = 0x80;
    (pIspChData->_stIspCfgAttr).tAwbWin.u2BlkNum_y = 0x5a;
    CamOsMemset(&(pIspChData->_stIspCfgAttr).tAfWin, 0, 0x10c);
    (pIspChData->_stIspCfgAttr).tAfWin.u16AfRoiMode = 0;
    (pIspChData->_stIspCfgAttr).tAfWin.u16VerticalBlockNum = 1;
    u32Val = 0;
    pVal3 = (pIspChData->_stIspCfgAttr).tAfWin.AfSubWin;
    do
    {
        u32Val3 = (u32Val & 3) * 0x100;
        pVal3->x_start = u32Val3;
        pVal3->x_end = u32Val3 + 0xff;
        u32Val2 = u32Val >> 2;
        u32Val++;
        u32Val3 = u32Val2 * 0x100;
        pVal3->y_start = u32Val3;
        pVal3->y_end = u32Val3 + 0xff;
        pVal3++;
    } while (u32Val != 0x10);
    CamOsMemset(&(pIspChData->_stIspCfgAttr).tAfFilterAttr, 0, 0x54);
    CamOsMemset(&(pIspChData->_stIspCfgAttr).tAfFilterSq, 0, 0x5a);
    CamOsMemset(&(pIspChData->_stIspCfgAttr).tAfYParam, 0, 3);
    pVal = &(pIspChData->_stIspCfgAttr).aeSource;
    pVal2 = &(pIspChData->_stIspCfgAttr).histoSource;
    pVal->select = 0x05;
    pVal->dirty = 0;
    pVal2->select = 0x05;
    pVal2->dirty = 0;
    (pIspChData->_stIspCfgAttr).u8AfSource = 0;
    pVal = &(pIspChData->_stIspCfgAttr).awbSource;
    pVal->select = 0x04;
    pVal->dirty = 0;
    pIspChData->_eIspAwbSrcSel = E_AWB_SOURCE_P0_ALSC_AF_HDR;
    pIspChData->_eIspAwbSrcSelDefSe = E_AWB_SOURCE_P0_OBC_BF_HDR;
    pIspChData->_eIspHistoSrcSel = E_HISTO_SOURCE_FROM_P0_WBG_AF_HDR;
    pIspChData->bIsInsideLdcUsed = pstCommonIspChnRes->bLdcEnable;
    return 0;
}







int COMMON_ISP_BindVifWdma2IspDevice(MS_U32 nVpeBindWdmaId, MS_U32 nIspDevId)
{
    ISPSCL_ISRCB_Handle stISPSCLISRCBHandle;
    int s32Val;
    MS_U32 stMSU32;
    MS_U32 stMSU322;

    if (nVpeBindWdmaId < 12)
    {
        g_u32Wdma2IspDevIdMap[nVpeBindWdmaId] = (u32)(nIspDevId == 0);
        if (g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId] == 0)
        {
            stMSU32 = nVpeBindWdmaId;
            stMSU322 = nIspDevId;
            ISPMID_DBG("[%s] BindId=%d\n", __FUNCTION__, nVpeBindWdmaId);
            stISPSCLISRCBHandle = (*g_mi_vif_internal_apis.ISPSCL_ISRCB_RegisterCallback)(0, nVpeBindWdmaId, COMMON_ISP_PROC_SensorFrameDoneISR, (void *)nVpeBindWdmaId, (void *)nIspDevId);
            g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId] = stISPSCLISRCBHandle;
        }
        s32Val = 0;
        g_stCommonIspSysInfo.u32SnrFrameDoneRefCnt[nVpeBindWdmaId]++;
    }
    else
    {
        s32Val = -1;
    }
    return s32Val;
}




int COMMON_ISP_UnbindVifWdma2IspDevice(MS_U32 nVpeBindWdmaId)
{
    if (nVpeBindWdmaId >= 12)
    {
        return -1;
    }
    g_stCommonIspSysInfo.u32SnrFrameDoneRefCnt[nVpeBindWdmaId]--;
    if ((int)g_stCommonIspSysInfo.u32SnrFrameDoneRefCnt[nVpeBindWdmaId] < 1)
    {
        g_u32Wdma2IspDevIdMap[nVpeBindWdmaId] = 0;
        if (g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId] != NULL)
        {
            g_mi_vif_internal_apis.ISPSCL_ISRCB_UnRegisterCallback(g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId]);
            g_stCommonIspSysInfo.hIsrCB_SnrFrameDone_Hnd[nVpeBindWdmaId] = NULL;
        }
    }
    return 0;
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

void COMMON_ISP_ChnClose(CommonIspChData_t *pIspChData, IspCloseState_e eIspCloseState)
{
    MS_BOOL bVal;
    MS_U32 nVifCh;
    u32 u32Val;
    u32 u32Val2;

    u32Val2 = eIspCloseState - E_ISP_CLOSE_STATE_DISABLE;
    COMMON_ISP_UnbindVifWdma2IspDevice(pIspChData->_uIspWdmaBindId);
    if (u32Val2 < 2)
    {
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData, E_ALGO_TYPE_AE, 0);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData, E_ALGO_TYPE_AWB, 0);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData, E_ALGO_TYPE_AF, 0);
        LIBCAMERA_CameraIspAlgo3aIqDeInit(pIspChData);
    }
    else if (eIspCloseState == E_ISP_CLOSE_STATE_REOPEN)
    {
        bVal = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
        if ((bVal != 0) && (pIspChData->_bIspInject3aProc == 0))
        {
            nVifCh = COMMON_ISP_GetVifChBySensorId(pIspChData->_uIspSensorBindId);
            LIBCAMERA_CameraIspAlgoDoHdrLinearAeConversion(nVifCh, pIspChData);
        }
        DrvAeInitParamConversion((pIspChData->tAe).hAe, &(pIspChData->tAe).tAeInitParam);
        COMMON_ISP_PROC_Cus3aReopenEvent(pIspChData);
    }
    COMMON_ISP_EnableChnCus3A(pIspChData->_uIspDevId, pIspChData->_uIspChnId, 0);
    COMMON_ISP_SetBypassCus3A(pIspChData->_uIspDevId, pIspChData->_uIspChnId, 7, 0);
    IspMidWorkFlush(&pIspChData->_stIspIqWQ);
    if (u32Val2 < 2)
    {
        IspMidWorkDestroy(&pIspChData->_stIspIqWQ);
        if (eIspCloseState != E_ISP_CLOSE_STATE_DESTROY)
            goto next;
    }
    else if ((eIspCloseState != E_ISP_CLOSE_STATE_REOPEN) ||
             (bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID),
              bVal == 0))
        goto next;
    COMMON_ISP_WdrDeInit(pIspChData);
    COMMON_ISP_3dnrDeInit(pIspChData);
    COMMON_ISP_HdrPipeDeInit(pIspChData);
    DRV_ISP_DMA_ExtWdmaActDisable(g_stDrvIspHnd + pIspChData->_uIspDevId, ISP_WDMA_ISP_OUT, 0x01);
    DRV_ISP_3aStatisticDisable(g_stDrvIspHnd + pIspChData->_uIspDevId);
    COMMON_ISP_InsideLdcOffline(pIspChData);
    COMMON_ISP_InsideLdcDeinit(pIspChData);
    if (eIspCloseState == E_ISP_CLOSE_STATE_DESTROY)
    {
        u32Val = pIspChData->_uIspDevId;
        bVal = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
        DRV_ISP_PowerOff(u32Val, g_stDrvIspHnd + u32Val, bVal);
    }
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_3DNR, (void *)0);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_HDR, (void *)0);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_ROT, (void *)0);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_TNR, (void *)0);
    DRV_ISP_ModuleDown(g_stDrvIspHnd + pIspChData->_uIspDevId, E_ISP_MODULE_WDR, (void *)0);
next:
    COMMON_ISP_MloadDeInit(pIspChData);
    COMMON_ISP_WdrReleaseBuffer(pIspChData);
    COMMON_ISP_3dnrReleaseBuffer(pIspChData, 0x01, 0x01);
    if (u32Val2 < 2)
    {
        COMMON_ISP_StatsReleaseBuffer(pIspChData);
        bVal = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
        u32Val = 0;
        if (bVal != 0)
        {
            u32Val = pIspChData->_uIspSensorBindId;
        }
        if (pIspChData->_pIsp3aCfgBufHnd != (ISP_CFG_BUF_HANDLE)0)
        {
            LIBCAMERA_CameraIspAlgoUnloadIqFile(u32Val, &pIspChData->_pIsp3aCfgBufHnd);
        }
        COMMON_ISP_InsideLdcDeinit(pIspChData);
        if (eIspCloseState == E_ISP_CLOSE_STATE_DESTROY)
        {
            COMMON_ISP_CmdqReleaseBuffer(pIspChData);
        }
        pIspChData->_bIspChnEn = 0;
        g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[pIspChData->_uIspChnId] =
            (CommonIspChData_t *)0;
        if (pIspChData != (CommonIspChData_t *)0)
        {
            CamOsMemRelease(pIspChData);
            return;
        }
    }
    else
    {
        BufPoolFlush(pIspChData->hIspStatsBufPoolHnd);
        pIspChData->hIspStatsBufWorkingHnd = (BufHandle)0;
        pIspChData->hIspStatsBufFinishedHnd = (BufHandle)0;
    }
    return;
}

MS_BOOL COMMON_ISP_Create(struct MI_ISP_IMPL_ChnRes_s *pstCommonIspChnRes, struct MI_ISP_IMPL_SubChnRes_s *pstCommonIspSubChnRes, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MS_BOOL bVal;
    u32 u32Val;
    MS_U32 nSensorId;
    MS_U32 stMSU32;
    MI_S32 stS32;
    CameraBayerID_e stCameraBayerIDe;
    int s32Val;
    SEN_RGBIR stSENRGBIR;
    CommonIspChData_t *pIspChData;
    u32 nDevId;

    static const IspSensorBayer_t atSensorBayer[12] = {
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

    if (pstCommonIspSubChnRes == (MI_ISP_IMPL_SubChnRes_t *)0)
    {
        return 0;
    }
    if ((pstCommonIspSubChnRes->u32MhalDevId != 0) || (pstCommonIspSubChnRes->u32MhalChnId > 0x1f))
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return 0;
        }
        CamOsPrintf("[%s] ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__,
                    pstCommonIspSubChnRes->u32MhalDevId, pstCommonIspSubChnRes->u32MhalChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    ISPMID_DBG("[%s] DevId=%d, ChnId=%d .........>>>>>>\n", __FUNCTION__, pstCommonIspSubChnRes->u32MhalDevId, pstCommonIspSubChnRes->u32MhalChnId);
    if (g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId]._pIspChDatas
            [pstCommonIspSubChnRes->u32MhalChnId] == (CommonIspChData_t *)0)
    {
        pIspChData = CamOsMemAlloc(0x41db0);
        if (pIspChData == (CommonIspChData_t *)0)
        {
            u32Val = IspLogGetEn();
            if ((u32Val & 1) == 0)
            {
                bVal = 0;
            }
            else
            {
                CamOsPrintf(KERN_ERR "[%s] Allocate ISP channel data failed\n", __FUNCTION__);
                bVal = 0;
            }
            goto next;
        }
        CamOsMemset(pIspChData, 0, 0x41db0);
        g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId]._pIspChDatas
            [pstCommonIspSubChnRes->u32MhalChnId] = pIspChData;
        ISPMID_INFO(KERN_WARNING "ChData area = %d", 0x41db0);
        pIspChData->_uIspDevId = pstCommonIspSubChnRes->u32MhalDevId;
        pIspChData->_uIspChnId = pstCommonIspSubChnRes->u32MhalChnId;
    }
    else
    {
        ISPMID_DBG(KERN_WARNING "[%s] DevId=%d, ChnId=%d ChnData should not exist at this time!\n", __FUNCTION__, pstCommonIspSubChnRes->u32MhalDevId, pstCommonIspSubChnRes->u32MhalChnId);
        pIspChData = g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId]._pIspChDatas
                         [pstCommonIspSubChnRes->u32MhalChnId];
    }
    pIspChData->_uIspCtrlFlag = 15;
    nSensorId = COMMON_ISP_MHalSensorBindIdToIspSensorBindId((pstCommonIspSubChnRes->stMhalIspInputCfg).eSensorBind);
    stMSU32 = COMMON_ISP_GetVifChBySensorId(nSensorId);
    bVal = COMMON_ISP_SensorBindExist(nSensorId);
    nDevId = 0;
    if (bVal != 0)
    {
        nDevId = nSensorId;
    }
    bVal = COMMON_ISP_SensorBindExist(nSensorId);
    if (bVal == 0)
    {
        if ((int)(pstCommonIspSubChnRes->stMhalIspInputCfg).eSensorBind < 0)
        {
            pIspChData->_uIspCtrlFlag = pIspChData->_uIspCtrlFlag | 0x70;
        }
    }
    else
    {
        pIspChData->_uIspCtrlFlag = pIspChData->_uIspCtrlFlag | 0x70;
        stS32 = (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetPlaneInfoByChn)(stMSU32, &pIspChData->_stIspSnrInfo);
        if ((stS32 != 0))
        {
            ISPMID_DBG("[%s] Line:%d, DrvSensorGetXXX FAIL! nVifCh = %d\n", __FUNCTION__, 0x1a65, stMSU32);
        }
        (pIspChData->_stIspSnrShutterInfo).min = (pIspChData->_stIspSnrInfo).u32AEShutter_min;
        (pIspChData->_stIspSnrShutterInfo).max = (pIspChData->_stIspSnrInfo).u32AEShutter_max;
        (pIspChData->_stIspSnrShutterInfo).step = (pIspChData->_stIspSnrInfo).u32AEShutter_step;
        pIspChData->_u32IspSnrMinGainInfo = (pIspChData->_stIspSnrInfo).u32AEGain_min;
        pIspChData->_u32IspSnrMaxGainInfo = (pIspChData->_stIspSnrInfo).u32AEGain_max;
        stCameraBayerIDe = COMMON_ISP_MiPixelFormatToBayerId((pstCommonIspSubChnRes->stMhalIspInputCfg).ePixelFormat);
        if (stCameraBayerIDe == eCamerBayerID_Invalid)
        {
            (pIspChData->_stIspCfgAttr).eSnrBayerID = BAYER_RG;
            stSENRGBIR = RGBIR_NONE;
        }
        else
        {
            (pIspChData->_stIspCfgAttr).eSnrBayerID = atSensorBayer[stCameraBayerIDe].eBayerId;
            stSENRGBIR = atSensorBayer[stCameraBayerIDe].eRgbIrId;
        }
        (pIspChData->_stIspCfgAttr).eSnrRgbIrId = stSENRGBIR;
    }
    s32Val = LIBCAMERA_CameraIspAlgoLoadIqFile(nDevId, &pIspChData->_pIsp3aCfgBufHnd);
    if (s32Val == 0)
    {
        if ((pstChAttr->stIspCustIqParam).stVersion.u32Size == 0)
        {
            (pIspChData->tAe).tAeOutput.IspGain = 0x400;
            (pIspChData->tAe).tAeOutput.Shutter = 300;
            (pIspChData->tAe).tAeOutput.SensorGain = 0x400;
            (pIspChData->tAe).tAeOutput.IspGainHDR = 0x400;
            (pIspChData->tAe).tAeOutput.ShutterHDR = 0x1e;
            (pIspChData->tAe).tAeOutput.SensorGainHDR = 0x400;
            (pIspChData->tAwb).tAwbOutput.tGain.nRgain = 0x400;
            (pIspChData->tAwb).tAwbOutput.tGain.nGrgain = 0x400;
            (pIspChData->tAwb).tAwbOutput.tGain.nGbgain = 0x400;
            (pIspChData->tAwb).tAwbOutput.tGain.nBgain = 0x400;
        }
        else if ((pstChAttr->stIspCustIqParam).stVersion.u32Revision == 1)
        {
            LIBCAMERA_CameraIspAlgoSnrEarlyInitParam((MasterEarlyInitParam_t *)(pstChAttr->stIspCustIqParam).stVersion.u8Data, pIspChData);
        }
        COMMON_ISP_EnableChnCus3A(pstCommonIspSubChnRes->u32MhalDevId, pstCommonIspSubChnRes->u32MhalChnId,
                                  g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId]._uIspCus3aFlags
                                      [pstCommonIspSubChnRes->u32MhalChnId]);
        pIspChData->_uIspSensorBindId = nSensorId;
        COMMON_ISP_3aIqCreate(pIspChData, g_stIspAlgoInputHnd + pstCommonIspSubChnRes->u32MhalDevId);
        CamOsPrintf("%s Load iq file SUCCESS\n", __FUNCTION__);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData, E_ALGO_TYPE_AE, 0x01);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData, E_ALGO_TYPE_AWB, 0x01);
        COMMON_ISP_PROC_Cus3aTriggerAlgoEvent(pIspChData, E_ALGO_TYPE_AF, 0x01);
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
        ISPMID_DBG(KERN_ERR "[%s] Load iq file FAIL\n", __FUNCTION__);
        CamOsPrintf("%s Load iq file FAIL\n", __FUNCTION__);
    }
    bVal = 0x01;
next:
    CamOsMutexUnlock(&g_stCommonIspDev[pstCommonIspSubChnRes->u32MhalDevId].stIspMutexLock);
    return bVal;
}

MS_BOOL COMMON_ISP_Open(struct MI_ISP_IMPL_SubChnRes_s *pstCommonIspChnRes)
{
    MS_BOOL bOthersOpened;
    MS_BOOL bVal;
    u32 u32Val;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    HAL_ISP_HANDLE stHALISPHANDLE;
    char *szFmt;
    CameraPixelFmtDomain_e stCameraPixelFmtDomain;
    CameraPixelFmtDomain_e ePixelFmtDomain;
    CameraBayerID_e eBayerId;
    CameraYuvOrder_e eYuvOrder;
    MI_U32 stU32;
    CommonIspChData_t *pVal;
    u32 u32Val2;
    u32 u32Val3;
    MS_U32 stMSU32;
    int s32Val;
    CommonIspChData_t *pIspChData;
    MI_SYS_PixelFormat_e eFmt;
    MS_U32 u32AllocFailStatus;
    MHalIspAllocPhyMem_t *pstAlloc;
    u32 u32InWidth;
    u32 u32Val4;
    u8 u8Val;
    MI_U32 stU32s[3];

    if (pstCommonIspChnRes == (MI_ISP_IMPL_SubChnRes_t *)0)
    {
        return false;
    }
    if ((pstCommonIspChnRes->u32MhalDevId != 0) || (pstCommonIspChnRes->u32MhalChnId > 0x1f))
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
        {
            return false;
        }
        CamOsPrintf("[%s] ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__,
                    pstCommonIspChnRes->u32MhalDevId, pstCommonIspChnRes->u32MhalChnId);
        return false;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    u32Val = IspLogGetEn();
    if (u32Val & 1)
    {
        stMSU32 = pstCommonIspChnRes->u32MhalDevId;
        stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(stMSU32);
        stHALISPHANDLE = COMMON_ISP_GetHalHnd(stMSU32);
        CamOsPrintf("[%s] Drv DrvHnd=0x%x, HalHnd=0x%x .........>>>>>>\n", __FUNCTION__, stDRVISPHANDLE,
                    stHALISPHANDLE);
    }
    ISPMID_DBG("[%s] Def DrvHnd=0x%x, HalHnd=0x%x .........>>>>>>\n", __FUNCTION__, g_stDrvIspHnd + pstCommonIspChnRes->u32MhalDevId, g_stDrvIspHnd[pstCommonIspChnRes->u32MhalDevId].hHalIspHnd);
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(pstCommonIspChnRes->u32MhalDevId);
    if (stDRVISPHANDLE == (DRV_ISP_HANDLE)0)
    {
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            szFmt = "[%s] DrvHnd NULL\n";
        next:
            CamOsPrintf(szFmt, __FUNCTION__);
        }
    }
    else
    {
        bVal = HalIspCheckChipCapability((pstCommonIspChnRes->stMhalIspInputCfg).u32Width,
                                         (pstCommonIspChnRes->stMhalIspInputCfg).u32Height);
        if (bVal != 0)
        {
            pIspChData = g_stCommonIspDev[pstCommonIspChnRes->u32MhalDevId]._pIspChDatas
                             [pstCommonIspChnRes->u32MhalChnId];
            if (pIspChData == (CommonIspChData_t *)0)
            {
                ISPMID_DBG(KERN_WARNING "[%s] DevId=%d, ChnId=%d ChnData should be created at this time!\n", __FUNCTION__, pstCommonIspChnRes->u32MhalDevId, pstCommonIspChnRes->u32MhalChnId);
                pIspChData = CamOsMemAlloc(0x41db0);
                if (pIspChData == (CommonIspChData_t *)0)
                {
                    u32Val = IspLogGetEn();
                    if (u32Val & 1)
                    {
                        szFmt = KERN_ERR "[%s] Allocate ISP channel data failed\n";
                        goto next;
                    }
                    goto next3;
                }
                CamOsMemset(pIspChData, 0, 0x41db0);
                g_stCommonIspDev[pstCommonIspChnRes->u32MhalDevId]._pIspChDatas
                    [pstCommonIspChnRes->u32MhalChnId] = pIspChData;
                ISPMID_INFO(KERN_WARNING "ChData area = %d", 0x41db0);
            }
            stMSU32 = pstCommonIspChnRes->u32MhalDevId;
            stCameraPixelFmtDomain = COMMON_ISP_ChnOpenedNum(stMSU32);
            if (stCameraPixelFmtDomain == 0)
            {
                if (((pstCommonIspChnRes->stMhalIspAlloc).alloc ==
                     NULL) ||
                    ((pstCommonIspChnRes->stMhalIspAlloc).free == NULL))
                {
                    ISPMID_DBG("[%s] New MemAlloc=NULL\n", __FUNCTION__);
                }
                else
                {
                    pstAlloc = &pstCommonIspChnRes->stMhalIspAlloc;
                    CamOsMemcpy(&g_stCommonIspDev[stMSU32]._stIspMemAlloc, pstAlloc, 0x14);
                    ISPMID_DBG("[%s] New MemAlloc=0x%x, alloc=0x%x, free=0x%x ~~~~~~\n", __FUNCTION__, pstAlloc->alloc, (pstCommonIspChnRes->stMhalIspAlloc).free, (pstCommonIspChnRes->stMhalIspAlloc).map);
                }
            }
            u32Val3 = (pstCommonIspChnRes->stMhalIspInputCfg).u32RdmaHwStartOffsetX;
            u32Val = (pstCommonIspChnRes->stMhalIspInputCfg).u32Width;
            eFmt = (pstCommonIspChnRes->stMhalIspInputCfg).ePixelFormat;
            if (u32Val3 > 0x3f)
            {
                u32Val3 = 0;
            }
            if (u32Val3 < u32Val)
            {
                u32InWidth = (u32Val - u32Val3);
            }
            if (u32Val <= u32Val3)
            {
                u32InWidth = 0;
            }
            ePixelFmtDomain =
                COMMON_ISP_MiPixelFormatToDomain(eFmt, (pstCommonIspChnRes->stMhalIspInputCfg).eDataPrecision,
                                                 (pstCommonIspChnRes->stMhalIspInputCfg).eInput,
                                                 (pstCommonIspChnRes->stMhalIspInputCfg).u32DmaFbcEnable);
            stMSU32 = (pstCommonIspChnRes->stMhalIspInputCfg).u32Height;
            eBayerId = COMMON_ISP_MiPixelFormatToBayerId(eFmt);
            eYuvOrder = COMMON_ISP_MiPixelFormatToYuvOrder(eFmt, (MS_BOOL *)0, (MS_BOOL *)0);
            ISPMID_DBG("[%s][MI] Input:%d, Hdr:%d, 3dnr:%d\n", __FUNCTION__, (pstCommonIspChnRes->stMhalIspInputCfg).eInput, (pstCommonIspChnRes->stMhalIspInputCfg).stHdrCfg.eHDRMode, (pstCommonIspChnRes->stMhalIspInputCfg).u323DNRLevel);
            ISPMID_DBG("[%s][MI] PixelFmt:%d, Data:%d, Fbc:%d\n", __FUNCTION__, (pstCommonIspChnRes->stMhalIspInputCfg).ePixelFormat, (pstCommonIspChnRes->stMhalIspInputCfg).eDataPrecision, (pstCommonIspChnRes->stMhalIspInputCfg).u32DmaFbcEnable);
            ISPMID_DBG("[%s] W=%d, H=%d, PixelFmtDomain=%d, BayerId=%d, YuvOrder=%d\n", __FUNCTION__, u32InWidth, stMSU32, ePixelFmtDomain, eBayerId, eYuvOrder);
            COMMON_ISP_InitChnSensor(pstCommonIspChnRes, pIspChData, u32InWidth, stMSU32, ePixelFmtDomain, eBayerId);
            COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, (MHAL_CMDQ_CmdqInterface_t *)0, E_ISP_CMDQ_IF_CB_RIU);
            if (pIspChData->_bIspChnEn == 0)
            {
                ISPMID_DBG("=== New-Open ===\n");
                IspMidWorkCreate(&pIspChData->_stIspIqWQ);
                bVal = COMMON_ISP_IsRealtimeMode(~eRealTimeModeNoHDR, (pstCommonIspChnRes->stMhalIspInputCfg).eInput);
                bOthersOpened = false;
                if ((bVal != 0) && (stCameraPixelFmtDomain != 0))
                {
                    bOthersOpened = true;
                    s32Val = 0;
                    do
                    {
                        pVal = g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[s32Val];
                        if ((pVal != (CommonIspChData_t *)0) && (pVal->_bIspChnEn != 0))
                        {
                            pVal->_u64IspFrameCount = 0;
                            g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[s32Val]->_u32IspPipeAction =
                                0x13;
                            (g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[s32Val]->_stIspRotCfgParam).u32RotAction = 3;
                            (g_stCommonIspDev[pIspChData->_uIspDevId]._pIspChDatas[s32Val]->_stIspRotCfgParam).u16RotFrameCount = 0;
                        }
                        s32Val++;
                    } while (s32Val != 0x20);
                    DRV_ISP_WORK_ThreadWqFlush(pIspChData->_uIspDevId);
                }
            }
            else
            {
                ISPMID_DBG("=== Re-Open ===\n");
                if (stCameraPixelFmtDomain == 1)
                {
                    DRV_ISP_WORK_ThreadWqFlush(pIspChData->_uIspDevId);
                }
                COMMON_ISP_ChnClose(pIspChData, E_ISP_CLOSE_STATE_REOPEN);
                bOthersOpened = false;
            }
            bVal = COMMON_ISP_IsBayer(ePixelFmtDomain, pIspChData);
            bVal = HalIspIsModuleDomainSupported(E_ISP_MODULE_ROT, bVal);
            if ((bVal == 0) ||
                (s32Val = COMMON_ISP_RotAllocateBuffer(pstCommonIspChnRes, pIspChData, u32InWidth, stMSU32, 0), s32Val != -1))
            {
                u32AllocFailStatus = 0;
            }
            else
            {
                u32AllocFailStatus = 4;
            }
            bVal = COMMON_ISP_IsBayer(ePixelFmtDomain, pIspChData);
            bVal = HalIspIsModuleDomainSupported(E_ISP_MODULE_3DNR, bVal);
            if ((bVal != 0) &&
                (s32Val = COMMON_ISP_3dnrAllocateBuffer(pstCommonIspChnRes, pIspChData, u32InWidth, stMSU32,
                                                        u32AllocFailStatus),
                 s32Val == -1))
            {
                bVal = HalIspIsModuleAfterRot(E_ISP_MODULE_3DNR);
                if (bVal == 0)
                {
                    u32AllocFailStatus = 0x14;
                }
                else
                {
                    u32AllocFailStatus |= 0x10;
                }
            }
            bVal = COMMON_ISP_IsBayer(ePixelFmtDomain, pIspChData);
            bVal = HalIspIsModuleDomainSupported(E_ISP_MODULE_HDR, bVal);
            if ((bVal != 0) && (s32Val = COMMON_ISP_IsSync3aMode(0), s32Val == -1))
            {
                u32AllocFailStatus |= 2;
            }
            bVal = COMMON_ISP_IsBayer(ePixelFmtDomain, pIspChData);
            bVal = HalIspIsModuleDomainSupported(E_ISP_MODULE_WDR, bVal);
            if ((bVal != 0) &&
                (s32Val = COMMON_ISP_WdrAllocateBuffer(pstCommonIspChnRes, pIspChData, u32InWidth, stMSU32,
                                                       u32AllocFailStatus),
                 s32Val == -1))
            {
                u32AllocFailStatus |= 0x20;
            }
            bVal = COMMON_ISP_IsBayer(ePixelFmtDomain, pIspChData);
            bVal = HalIspIsModuleDomainSupported(E_ISP_MODULE_STATS, bVal);
            if ((bVal != 0) &&
                (s32Val = COMMON_ISP_StatsAllocateBuffer(pstCommonIspChnRes, pIspChData, u32InWidth, stMSU32,
                                                         u32AllocFailStatus),
                 s32Val == -1))
            {
                u32AllocFailStatus |= 0x800;
            }
            bVal = COMMON_ISP_IsBayer(ePixelFmtDomain, pIspChData);
            bVal = HalIspIsModuleDomainSupported(E_ISP_MODULE_MLOAD, bVal);
            if ((bVal != 0) &&
                (s32Val = COMMON_ISP_MloadInit(pstCommonIspChnRes, pIspChData), s32Val != 0))
            {
                u32AllocFailStatus |= 0x400;
            }
            bVal = COMMON_ISP_IsBayer(ePixelFmtDomain, pIspChData);
            HalIspIsModuleDomainSupported(E_ISP_MODULE_LDC, bVal);
            bVal = COMMON_ISP_IsBayer(ePixelFmtDomain, pIspChData);
            bVal = HalIspIsModuleDomainSupported(E_ISP_MODULE_CMDQ, bVal);
            if ((bVal != 0) &&
                (s32Val = COMMON_ISP_CmdqAllocateBuffer(pstCommonIspChnRes, pIspChData, u32InWidth, stMSU32,
                                                        u32AllocFailStatus),
                 s32Val == -1))
            {
                u32AllocFailStatus |= 0x2000;
            }
            COMMON_ISP_InitChnFmt(pstCommonIspChnRes, pIspChData, u32InWidth, stMSU32, ePixelFmtDomain, eBayerId,
                                  eYuvOrder, u32AllocFailStatus, bOthersOpened);
            COMMON_ISP_InitIspAttr(pstCommonIspChnRes, pIspChData, u32InWidth, stMSU32, ePixelFmtDomain, eBayerId,
                                   eYuvOrder, u32AllocFailStatus);
            COMMON_ISP_EnableChnInject3aProc(pIspChData->_uIspDevId, pIspChData->_uIspChnId,
                                             g_stCommonIspDev[pIspChData->_uIspDevId]._bIspInject3aProcs[pIspChData->_uIspChnId]);
            COMMON_ISP_EnableChnCus3A(pIspChData->_uIspDevId, pIspChData->_uIspChnId,
                                      g_stCommonIspDev[pIspChData->_uIspDevId]._uIspCus3aFlags[pIspChData->_uIspChnId]);
            u32Val = IspLogGetEn();
            if ((u32Val & 1) != 0)
            {
                u32Val = DRV_ISP_VifGetInputMask(g_stDrvIspHnd + pIspChData->_uIspDevId);
                ePixelFmtDomain = stCameraPixelFmtDomain;
                CamOsPrintf("\n===== [%s] begin ===== VifMask:%x, IspChn:%d PreOpen:%d\n", __FUNCTION__, u32Val, pIspChData->_uIspChnId, stCameraPixelFmtDomain);
            }
            ISPMID_DBG("Mode:%d, HdrType:%d, Ack:%d\n", pIspChData->_eIspRunMode, (pIspChData->stHdrCfg).eHDRMode, (u32)(pIspChData->_stIspCfgAttr).u8IspAckTie1Mask);
            ISPMID_DBG("3DNR=%d, Rotation=%d, YuvDomain=%d\n", pIspChData->_uIsp3dnrLevel, pIspChData->_eIspRotationType, (u32)(pIspChData->_stIspCfgAttr)._bIsDomainYUV);
            u32Val = IspLogGetEn();
            if ((u32Val & 1) != 0)
            {
                eYuvOrder = (CameraYuvOrder_e)(pIspChData->_stIspCfgAttr).u16IQHeight;
                eBayerId = (CameraBayerID_e)(pIspChData->_stIspCfgAttr).u16IQWidth;
                ePixelFmtDomain = (pIspChData->_stIspCfgAttr).tCrop.h;
                CamOsPrintf("In(%d, %d), Crop(%d, %d), IQ(%d, %d)\n",
                            (u32)(pIspChData->_stIspCfgAttr).u16InWidth,
                            (u32)(pIspChData->_stIspCfgAttr).u16InHeight,
                            (pIspChData->_stIspCfgAttr).tCrop.w, ePixelFmtDomain, eBayerId, eYuvOrder);
            }
            ISPMID_DBG("BayerID:%d, RgbIr:%d, DataPre:%d\n", (pIspChData->_stIspCfgAttr).eSnrBayerID, (pIspChData->_stIspCfgAttr).eSnrRgbIrId, (pIspChData->_stIspCfgAttr).eIspDataPrecision);
            ISPMID_DBG("CtrlFlag:0x%x, Cus3a:0x%x, InJect3a:%d, AllocFailFlag:0x%x\n", pIspChData->_uIspCtrlFlag, pIspChData->_uIspCus3aFlag, (u32)pIspChData->_bIspInject3aProc, u32AllocFailStatus);
            ISPMID_DBG("CtrlNum : (Gain, Shutter) = (%d,%d)\r\n", (pIspChData->_stIspSnrInfo).nAEGainCtrlNum, (pIspChData->_stIspSnrInfo).nAEShutterCtrlNum);
            if (pIspChData->_bIspChnEn == 0)
            {
                if (pIspChData->_pIsp3aCfgBufHnd == (ISP_CFG_BUF_HANDLE)0)
                {
                    ISPMID_ERR("\n%s _pIsp3aCfgBufHnd is NULL!", __FUNCTION__);
                    bVal = COMMON_ISP_SensorBindExist(pIspChData->_uIspSensorBindId);
                    u32Val4 = 0;
                    if (bVal != 0)
                    {
                        u32Val4 = pIspChData->_uIspSensorBindId;
                    }
                    s32Val = LIBCAMERA_CameraIspAlgoLoadIqFile(u32Val4, &pIspChData->_pIsp3aCfgBufHnd);
                    if (s32Val != 0)
                    {
                        u32Val2 = pIspChData->_uIspIqActIndex;
                        pIspChData->_uIspCtrlFlag = 0;
                        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg.r_gain = 0x400;
                        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg.gr_gain = 0x400;
                        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg.gb_gain = 0x400;
                        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.wbg.b_gain = 0x400;
                        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.isp_gain_p0 = 0x400;
                        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.isp_gain_p1 = 0x400;
                        pIspChData->tIq[u32Val2].tIqOutput.tIsp.Shd.isp_gain_post = 0x400;
                        (pIspChData->tAe).tAeOutput.IspGain = 0x400;
                        (pIspChData->tAe).tAeOutput.Shutter = 5000;
                        (pIspChData->tAe).tAeOutput.SensorGain = 0xc00;
                        (pIspChData->tAe).tAeOutput.SensorGainHDR = 0xc00;
                        (pIspChData->tAe).tAeOutput.IspGainHDR = 0x400;
                        (pIspChData->tAe).tAeOutput.ShutterHDR = 500;
                        (pIspChData->tAwb).tAwbOutput.tGain.nRgain = 0x400;
                        (pIspChData->tAwb).tAwbOutput.tGain.nBgain = 0x400;
                        (pIspChData->tAwb).tAwbOutput.tGain.nGrgain = 0x400;
                        (pIspChData->tAwb).tAwbOutput.tGain.nGbgain = 0x400;
                        ISPMID_ERR("\nLIBCAMERA_CameraIspAlgoLoadIqFile FAIL !!!!!! Line: %d", 0x1c90);
                        goto next2;
                    }
                }
                LIBCAMERA_CameraIspAlgo3aIqInit(pIspChData);
            }
            else
            {
                DrvAlgo_IF_IQ_ForceTrigIQ(pIspChData->tIq[pIspChData->_uIspIqActIndex].hIq, IQ_PA_ALL, 0);
                COMMON_ISP_PROC_Cus3aReopenEvent(pIspChData);
            }
        next2:
            COMMON_ISP_IqSizeInit(pIspChData);
            COMMON_ISP_BindVifWdma2IspDevice(pIspChData->_uIspWdmaBindId, pIspChData->_uIspDevId);
            bVal = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if (bVal != 0)
            {
                stU32s[0] = 0;
                stU32s[1] = 0;
                u8Val = 0;
                (*g_mi_vif_internal_apis.DRV_VIF_GetDevIDByPipeID)(pIspChData->_uIspWdmaBindId, stU32s);
                stU32 = (*g_mi_vif_internal_apis.DRV_VIF_COMMON_ChnId2DevId)(stU32s[0]);
                (*g_mi_vif_internal_apis.DRV_VIF_Dev2GroupId)((MI_U32)stU32, stU32s + 1);
                (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId)((u8)stU32s[1], (u8)stU32, (u8 *)&pIspChData->_uIspSensorBindId, &u8Val);
            }
            COMMON_ISP_RegisterCallbackAPI(pIspChData);
            g_stCommonIspDev[pIspChData->_uIspDevId]._uIspCurSerialCh = pIspChData->_uIspChnId;
            pIspChData->_bIspChnEn = 0x01;
            if (stCameraPixelFmtDomain == 0)
            {
                COMMON_ISP_CmdqReset(pIspChData->_uIspDevId, 0x01);
                COMMON_ISP_CmdqInit(pIspChData->_uIspDevId);
                u32Val2 = pIspChData->_uIspDevId;
                bVal = COMMON_ISP_IsFrameMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
                DRV_ISP_PowerOn(u32Val2, g_stDrvIspHnd + u32Val2, bVal);
            }
            s32Val = COMMON_ISP_FullConfig(pIspChData, E_ISP_STATE_INIT);
            if (s32Val == -1)
            {
                s32Val = 0xff;
            }
            else
            {
                s32Val = 0;
            }
            goto next4;
        }
        u32Val = IspLogGetEn();
        if (u32Val & 2)
        {
            szFmt = "[%s] Chip Capability FAIL\n";
            goto next;
        }
    }
next3:
    s32Val = 0xff;
next4:
    CamOsMutexUnlock(&g_stCommonIspDev[pstCommonIspChnRes->u32MhalDevId].stIspMutexLock);
    return s32Val == 0;
}











MS_BOOL COMMON_ISP_Close(MS_U32 uDevId, MS_U32 uChnId)
{
    MS_BOOL bVal;
    u32 u32Val;
    DRV_ISP_HANDLE stDRVISPHANDLE;
    MS_U32 stMSU32;
    MS_U32 nOthers;
    IspCloseState_e eIspCloseState;
    int s32Val;
    CommonIspChData_t *pIspChData;
    MS_U32 stMSU322;

    if ((uDevId != 0) || (uChnId > 0x1f))
    {
        stMSU32 = uDevId;
        stMSU322 = uChnId;
        u32Val = IspLogGetEn();
        if ((u32Val & 2) == 0)
        {
            return 0;
        }
        CamOsPrintf("[%s] ISP device/chn ID(%d, %d) Error!\n", __FUNCTION__, uDevId, uChnId);
        return 0;
    }
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    stDRVISPHANDLE = COMMON_ISP_GetDrvHnd(0);
    if (stDRVISPHANDLE != (DRV_ISP_HANDLE)0)
    {
        pIspChData = g_stCommonIspDev[0]._pIspChDatas[uChnId];
        if (pIspChData != (CommonIspChData_t *)0)
        {
            COMMON_ISP_CmdqPreSwitchMode(pIspChData->_uIspDevId, (MHAL_CMDQ_CmdqInterface_t *)0, E_ISP_CMDQ_IF_CB_RIU);
            stMSU32 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId);
            nOthers = stMSU32 - (pIspChData->_bIspChnEn != 0);
            u32Val = IspLogGetEn();
            if (u32Val & 1)
            {
                u32Val = DRV_ISP_VifGetInputMask(g_stDrvIspHnd + pIspChData->_uIspDevId);
                CamOsPrintf("\n===== [%s] begin dev%d chn%d ===== VifMask:%x, PreOpen:%d\n", __FUNCTION__, 0, uChnId, u32Val, stMSU32);
            }
            COMMON_ISP_UnRegisterCallbackAPI(pIspChData);
            bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
            if ((nOthers != 0) && ((bVal == 0) || (pIspChData->_bIspChnEn == 0)))
            {
            next:
                eIspCloseState = E_ISP_CLOSE_STATE_DISABLE;
            }
            else
            {
                COMMON_ISP_MaskIspInput(pIspChData->_uIspDevId, pIspChData, -1, 0x01, 0);
                COMMON_ISP_CmdqReset(pIspChData->_uIspDevId, 0x01);
                COMMON_ISP_CmdqDeInit(pIspChData->_uIspDevId);
                IspFrameCtxtRingBufFlush(g_stCommonIspDev[pIspChData->_uIspDevId].hProcFrameQueueHnd);
                DRV_ISP_WORK_ThreadWqFlush(pIspChData->_uIspDevId);
                if (nOthers != 0)
                    goto next;
                eIspCloseState = E_ISP_CLOSE_STATE_DESTROY;
            }
            s32Val = 0;
            COMMON_ISP_ChnClose(pIspChData, eIspCloseState);
            goto next2;
        }
        ISPMID_ERR("%s channel %u already closed\n", __FUNCTION__, uChnId);
    }
    s32Val = 0xff;
next2:
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return s32Val == 0;
}





MS_BOOL COMMON_ISP_Reset(MS_U32 uDevId)
{
    MS_BOOL bVal;
    u32 u32Val;
    int s32Val;

    if (uDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        s32Val = DRV_ISP_Reset(0);
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        bVal = (MS_BOOL)s32Val;
    }
    else
    {
        u32Val = IspLogGetEn();
        bVal = (MS_BOOL)(u32Val & 2);
        if ((u32Val & 2) != 0)
        {
            CamOsPrintf("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, uDevId);
            bVal = 0;
        }
    }
    return bVal;
}

MS_S32 COMMON_ISP_PmPreSuspend(MI_U32 uIspDevId, MI_BOOL bEnWaitProcDone)
{
    MS_BOOL bVal;
    MS_S32 stMSS32;
    int s32Val;
    CommonIspChData_t *pVal;
    int s32Val2;
    CommonIspChData_t **pVal2;

    if (uIspDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        ISPMID_DBG("#### [%s, #%d] start ####\n", __FUNCTION__, 0x1d4d);
        COMMON_ISP_CmdqPreSwitchMode(0, (MHAL_CMDQ_CmdqInterface_t *)0, E_ISP_CMDQ_IF_CB_RIU);
        s32Val = 0;
        pVal2 = g_stCommonIspDev[0]._pIspChDatas;
        do
        {
            pVal = *pVal2;
            if ((((pVal != (CommonIspChData_t *)0) && (pVal->_bIspChnEn != 0)) &&
                 (bVal = COMMON_ISP_IsRealtimeMode(pVal->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID),
                  bVal != 0)) &&
                (COMMON_ISP_MaskIspInput(pVal->_uIspDevId, (CommonIspChData_t *)0, -1, 0x01, 0x01),
                 bEnWaitProcDone != 0))
            {
                s32Val2 = 0x3e9;
                while ((bVal = HalIspGetInputMask(g_stDrvIspHnd[0].hHalIspHnd, 0), bVal == 0 &&
                                                                                       (s32Val2 = s32Val2 + -1, s32Val2 != 0)))
                {
                    CamOsMsSleep(1);
                }
            }
            s32Val++;
            pVal2++;
        } while (s32Val != 0x20);
        g_stCommonIspDev[0].bIspSuspendStatus = 0x01;
        ISPMID_DBG("#### [%s, #%d] end ####\n", __FUNCTION__, 0x1d6c);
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



MS_S32 COMMON_ISP_PmExitSuspend(MI_U32 uIspDevId)
{
    MS_S32 stMSS32;
    CommonIspChData_t *pVal;
    int s32Val;
    CommonIspChData_t **pVal2;

    if (uIspDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        ISPMID_DBG("#### [%s] start ####\n", __FUNCTION__);
        COMMON_ISP_CmdqPreSwitchMode(0, (MHAL_CMDQ_CmdqInterface_t *)0, E_ISP_CMDQ_IF_CB_RIU);
        s32Val = 0;
        pVal2 = g_stCommonIspDev[0]._pIspChDatas;
        do
        {
            pVal = *pVal2;
            if ((pVal != (CommonIspChData_t *)0) && (pVal->_bIspChnEn != 0))
            {
                COMMON_ISP_MaskIspInput(pVal->_uIspDevId, (CommonIspChData_t *)0, -1, 0, 0x01);
            }
            s32Val++;
            pVal2++;
        } while (s32Val != 0x20);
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
    u32 u32Val;
    int s32Val;
    char *szFmt;
    CommonIspChData_t *pVal;
    int s32Val2;
    CommonIspChData_t **pVal2;
    MS_BOOL bVal;

    if (uIspDevId != 0)
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, uIspDevId);
        return 0;
    }
    s32Val2 = 1000;
    while (s32Val = DRV_ISP_WORK_ThreadWqStatusNumWorks(0), s32Val != 0)
    {
        bVal = s32Val2 == 0;
        s32Val2 = s32Val2 + -1;
        if (bVal)
            goto next;
        CamOsMsSleep(1);
    }
    if (s32Val2 == 0)
    {
        u32Val = IspLogGetEn();
        if (!(u32Val & 2))
            goto next2;
        szFmt = "[%s] wait work E timeout\n";
    }
    else
    {
    next:
        u32Val = IspLogGetEn();
        if (!(u32Val & 1))
            goto next2;
        szFmt = "[%s] wait work E\n";
    }
    CamOsPrintf(szFmt, __FUNCTION__);
next2:
    CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
    COMMON_ISP_CmdqPreSwitchMode(0, (MHAL_CMDQ_CmdqInterface_t *)0, E_ISP_CMDQ_IF_CB_RIU);
    ISPMID_DBG("#### [%s, #%d] start ####\n", __FUNCTION__, 0x1dc1);
    s32Val2 = 0;
    pVal2 = g_stCommonIspDev[0]._pIspChDatas;
    do
    {
        pVal = *pVal2;
        if ((pVal != (CommonIspChData_t *)0) && (pVal->_bIspChnEn != 0))
        {
            pVal->_uIspCurSensorFID = 0;
            pVal->_uIspLastSensorFID = 0;
            pVal->nIspImageStoreCounter = 0;
            pVal->nIspImageStoreRdmaCounter = 0;
            pVal->u32ApplyIQFsCnt = 0;
            pVal->u32ApplyIQFsLostCnt = 0;
            pVal->u32ApplyDGainCnt = 0;
            pVal->u32ApplyDGainLostCnt = 0;
            pVal->u32MloadProcCnt = 0;
            pVal->u32MloadLostCnt = 0;
            pVal->_u32IspPipeAction = pVal->_u32IspPipeAction | 0x10;
        }
        s32Val2++;
        pVal2++;
    } while (s32Val2 != 0x20);
    IspFrameCtxtRingBufFlush(g_stCommonIspDev[0].hProcFrameQueueHnd);
    DRV_ISP_WORK_ThreadWqFlush(0);
    HalIspDisableInt(g_stDrvIspHnd[0].hHalIspHnd);
    HalIspIrqClearCounter(0);
    COMMON_ISP_CmdqReset(0, 0);
    DRV_ISP_PowerOff(0, g_stDrvIspHnd, 0);
    DRV_ISP_CLK_ClkOnOff(0, 0);
    DRV_ISP_CLK_ClkOnOff(1, 0);
    ISPMID_DBG("#### [%s, #%d] end ####\n", __FUNCTION__, 0x1e22);
    CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
    return 1;
}

MS_S32 COMMON_ISP_PmResume(MI_U32 uIspDevId)
{
    MS_BOOL bVal;
    u32 u32Val;
    u32 u32Rate;
    MS_U32 stMSU32;
    int s32Val;
    u8 *pu8Val;
    CommonIspChData_t *pIspChData;
    int s32Val2;
    int s32Val3;
    CommonIspChData_t **pVal;

    if (uIspDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        u32Rate = DRV_ISP_CLK_GetPreClkRate();
        DRV_ISP_CLK_SetRate(0, u32Rate);
        DRV_ISP_CLK_ClkOnOff(0, 0x01);
        DRV_ISP_CLK_ClkOnOff(1, 0x01);
        ISPMID_INFO(KERN_WARNING "#### [%s, #%d] start ####\n", __FUNCTION__, 0x1e45);
        COMMON_ISP_CmdqPreSwitchMode(0, (MHAL_CMDQ_CmdqInterface_t *)0, E_ISP_CMDQ_IF_CB_RIU);
        DRV_ISP_InitHw(g_stDrvIspHnd);
        HalIspInitSwIfWdma(g_stDrvIspHnd[0].hHalIspHnd);
        HalIspEnableInt(g_stDrvIspHnd[0].hHalIspHnd);
        s32Val2 = 0;
        DRV_ISP_ClrCmdqIrq(g_stDrvIspHnd, 1);
        s32Val3 = 0;
        DRV_ISP_ClrCmdqIrq(g_stDrvIspHnd, 0x800);
        DRV_ISP_ClrCmdqIrq(g_stDrvIspHnd, 0x100000);
        DRV_ISP_ClrCmdqIrq(g_stDrvIspHnd, 4);
        DRV_ISP_PowerOn(0, g_stDrvIspHnd, 0);
        pVal = g_stCommonIspDev[0]._pIspChDatas;
        do
        {
            pIspChData = *pVal;
            if ((pIspChData != (CommonIspChData_t *)0) && (pIspChData->_bIspChnEn != 0))
            {
                s32Val = 0;
                pu8Val = pIspChData->tIq[pIspChData->_uIspIqActIndex].tIqOutput.tIsp.dirty;
                do
                {
                    s32Val++;
                    *pu8Val = 0x01;
                    pu8Val++;
                } while (s32Val != 0x3e);
                s32Val = COMMON_ISP_FullConfig(pIspChData, E_ISP_STATE_INIT);
                if (s32Val == -1)
                {
                    s32Val2 = 0xff;
                    goto next;
                }
                bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
                if ((bVal != 0) && (stMSU32 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId), 1 < stMSU32))
                    break;
                s32Val3++;
            }
            s32Val2++;
            pVal++;
        } while (s32Val2 != 0x20);
        s32Val2 = 0;
    next:
        DRV_ISP_3aStatisticDisable(g_stDrvIspHnd);
        g_stCommonIspDev[0].bIspSuspendStatus = 0;
        ISPMID_DBG("#### [%s, #%d] Cnt=%d end ####\n", __FUNCTION__, 0x1e80, s32Val3);
        CamOsMutexUnlock(&g_stCommonIspDev[0].stIspMutexLock);
        u32Val = (u32)(s32Val2 == 0);
    }
    else
    {
        ISPMID_ERR("[%s] ISP device ID(%d) Error!\n", __FUNCTION__, uIspDevId);
        u32Val = 0;
    }
    return u32Val;
}

MS_S32 COMMON_ISP_PmResumeNotify(MI_U32 uIspDevId, MS_U32 bUnmask)
{
    MS_BOOL bVal;
    MS_S32 stMSS32;
    MS_U32 stMSU32;
    CommonIspChData_t *pIspChData;
    int s32Val;
    CommonIspChData_t **pVal;

    if (uIspDevId == 0)
    {
        CamOsMutexLock(&g_stCommonIspDev[0].stIspMutexLock);
        ISPMID_DBG("#### [%s] start ####\n", __FUNCTION__);
        COMMON_ISP_CmdqPreSwitchMode(0, (MHAL_CMDQ_CmdqInterface_t *)0, E_ISP_CMDQ_IF_CB_RIU);
        s32Val = 0;
        pVal = g_stCommonIspDev[0]._pIspChDatas;
        do
        {
            pIspChData = *pVal;
            if ((pIspChData != (CommonIspChData_t *)0) && (pIspChData->_bIspChnEn != 0))
            {
                bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
                if (bVal != 0)
                {
                    COMMON_ISP_MaskIspInput(pIspChData->_uIspDevId, pIspChData, 0, bUnmask == 1, 1);
                }
                COMMON_ISP_ProcFrameIQ(pIspChData, E_ISP_STATE_SET_AE);
                bVal = COMMON_ISP_IsRealtimeMode(pIspChData->_eIspRunMode, ~E_MHAL_ISP_INPUT_MODE_INVALID);
                if ((bVal != 0) && (stMSU32 = COMMON_ISP_ChnOpenedNum(pIspChData->_uIspDevId), 1 < stMSU32))
                    break;
            }
            s32Val++;
            pVal++;
        } while (s32Val != 0x20);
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





u32 COMMON_ISP_GetSensorFPS(MI_U32 param_1, MI_U32 *param_2)
{
    MI_S32 stS32;
    u32 u32Val;

    stS32 = (*g_mi_sensor_internal_apis.DRV_SENSOR_IF_GetFPS)(param_1, param_2);
    if (stS32 == 0)
    {
        if (999 < *param_2)
        {
            *param_2 = (((*param_2 + 999) / 1000) * 1000) / 1000;
        }
        u32Val = 1;
    }
    else
    {
        u32Val = 0;
    }
    return u32Val;
}


HAL_ISP_HANDLE COMMON_ISP_GetHalHnd(MS_U32 uDevId)
{
    return g_stDrvIspHnd[uDevId].hHalIspHnd;
}

DRV_ISP_HANDLE COMMON_ISP_GetDrvHnd(MS_U32 uDevId)
{
    return g_stDrvIspHnd + uDevId;
}

MS_BOOL COMMON_ISP_IsSync3aMode(CameraChGroup_e eSync3aGroup)
{
    return 0;
}

void COMMON_ISP_ApplyBypassMode(CommonIspChData_t *pIspChData, MS_U16 nDgainMode)
{
    IqWbgCfg_t stWbg;
    u32 u32Gain = 0;

    if (COMMON_ISP_GetDrvHnd(pIspChData->_uIspDevId) == NULL)
    {
        return;
    }
    CamOsMemset(&stWbg, 0, sizeof(stWbg));
    if (nDgainMode != 0)
    {
        u32Gain = 0x400;
        stWbg.r_gain = 0x400;
        stWbg.gr_gain = 0x400;
        stWbg.gb_gain = 0x400;
        stWbg.b_gain = 0x400;
    }
    DRV_ISP_ApplyDGain(&g_stDrvIspHnd[pIspChData->_uIspDevId], &stWbg, u32Gain, u32Gain, u32Gain, u32Gain, 10);
    HalIspApplyIspBypassMode(g_stDrvIspHnd[pIspChData->_uIspDevId].hHalIspHnd);
}
