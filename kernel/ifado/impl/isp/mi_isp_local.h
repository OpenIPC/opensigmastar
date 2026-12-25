#ifndef _IMPL_ISP_MI_ISP_LOCAL_H_
#define _IMPL_ISP_MI_ISP_LOCAL_H_

#include "../../interface/include/isp/mhal_vpe_isp.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "mi_isp_datatype.h"
#include "mi_isp_impl_datatype.h"

MI_BOOL MI_ISP_PLATFORM_SupportInputCrop(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);

MI_BOOL MI_ISP_PLATFORM_SupportRot(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_BOOL bY2bEnable);

MI_BOOL MI_ISP_PLATFORM_SupportRotType(MI_SYS_Rotate_e eRot);

MI_BOOL MI_ISP_PLATFORM_SupportFlip(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);

MI_BOOL MI_ISP_PLATFORM_SupportHdr(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_HDRType_e eHdrType);

MI_BOOL MI_ISP_PLATFORM_SupportHDRFusionType(MI_ISP_HDRFusionType_e eHDRFusionType);

MI_BOOL MI_ISP_PLATFORM_SupportHDRExposureType(MI_U16 u16HDRExposureTypeMask);

MI_BOOL MI_ISP_PLATFORM_SupportMirror(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);

MI_BOOL MI_ISP_PLATFORM_Support3DNR(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_3DNR_Level_e *pe3dnrLevel, MI_BOOL bY2bEnable);

MI_BOOL MI_ISP_PLATFORM_SupportDMA420(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);

MI_BOOL MI_ISP_PLATFORM_RotFlipRelyOn3Dnr(MI_SYS_Rotate_e eRot, MI_BOOL bFlip, MI_ISP_3DNR_Level_e e3dnrLevel);

MI_BOOL MI_ISP_PLATFORM_SupportOutputCEMode(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_PORT portId, MI_SYS_CompressMode_e eCompressMode);

MI_BOOL MI_ISP_PLATFORM_SupportInputCEMode(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_CompressMode_e eCompressMode);

MI_BOOL MI_ISP_PLATFORM_OutputCERelayOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL MI_ISP_PLATFORM_SupportPhylayoutType(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_FrameData_PhySignalType ePhylayoutType);

MI_BOOL MI_ISP_PLATFORM_SupportCRC(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_BOOL bCrcCheck);

MI_BOOL MI_ISP_PLATFORM_GetStrideAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16StrideAlign);

MI_BOOL MI_ISP_PLATFORM_GetOutputAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstOutputAlign);

MI_BOOL MI_ISP_PLATFORM_SupportY2B(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL MI_ISP_PLATFORM_MultiDevIdSupport(MI_ISP_DEV MultiDevId);

MI_BOOL MI_ISP_PLATFORM_GetRotExtraBufferEn(MI_SYS_WindowRect_t *pstInputWinSize, MI_U32 u32MaxFps, MI_BOOL *pbExtraEn);

MI_S32 MI_ISP_PLATFORM_GetInputMaxWidth(MI_U16 *pu16InputMaxWidth);

MI_S32 MI_ISP_PLATFORM_GetInputMinWidth(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pu16InputMinWidth, MI_BOOL bY2bEnable);

MI_S32 MI_ISP_PLATFORM_GetInputMinHeight(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pu16InputMinHeight, MI_BOOL bY2bEnable);

MI_S32 MI_ISP_PLATFORM_GetInputMaxHeight(MI_ISP_ChnParam_t *pstIspChnParam, MI_U16 *pu16InputMaxHeight);

MI_BOOL MI_ISP_PLATFORM_SupportInputPixel(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_PixelFormat_e eInputPixel);

MI_BOOL MI_ISP_PLATFORM_SupportOutputPixel(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_PORT portId, MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL MI_ISP_PLATFORM_InputCERelayOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat);

MI_S32 MI_ISP_CHECK_ChnParamValid(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam);

MI_S32 MI_ISP_CHECK_DevChnCreate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);

MI_S32 MI_ISP_CHECK_SubDevChnCreate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);

MI_S32 MI_ISP_CHECK_DevChnCreateOutputPortSupport(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId);

MI_S32 MI_ISP_CHECK_DevAttr(MI_ISP_DEV devId, MI_ISP_DevAttr_t *pstDevAttr);

MI_S32 MI_ISP_CHECK_ChnAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChannelAttr_t *pstChAttr);

MI_S32 MI_ISP_CHECK_DestroyDev(MI_ISP_DEV devId);

MI_S32 MI_ISP_CHECK_AllOutputUnbind(MI_ISP_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_ISP_CHECK_CustSegAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_CustSegAttr_t *pstCustSegAttr);

MI_S32 MI_ISP_CHECK_InputBuffValid(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo);

MI_S32 MI_ISP_CHECK_InputSizeValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);

MI_S32 MI_ISP_CHECK_OutputSizeValid(MI_ISP_OutPortParam_t *pstOutPortParam);

MI_S32 MI_ISP_CHECK_CropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstBuffSize);

MI_BOOL MI_ISP_CHECK_Y2BChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);

MI_BOOL MI_ISP_CHECK_ChnParamChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHalVpeIspRotationType_e eMhalIspRotType);

MI_S32 MI_ISP_CHECK_ZoomInfoValid(MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo);

MI_BOOL MI_ISP_CHECK_InputAttrChanged(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputPortRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo);

MI_S32 MI_ISP_CHECK_OutputPortBindType(MI_ISP_IMPL_PassOutputRes_t *pstOutputRes, MI_U8 u8PortId);

MI_S32 MI_ISP_CHECK_OutputBufferInfo(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_BOOL MI_ISP_CHECK_IsMultiPlane(MI_U32 u32TotalPlanenum);

MI_BOOL MI_ISP_CHECK_IsWaitDoneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx);

MI_BOOL MI_ISP_CHECK_InputModeChanged(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes);

MI_BOOL MI_ISP_CHECK_SensorPadIsValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo);

MI_S32 MI_ISP_DRVCFG_RequestEnableIrq(MI_ISP_DEV DevId, CamOsIrqHandler pfnIsr);

MI_S32 MI_ISP_DRVCFG_Init(MI_ISP_DEV DevId);

MI_S32 MI_ISP_DRVCFG_DeInit(MI_ISP_DEV DevId);

MI_S32 MI_ISP_DRVCFG_GetSwitchSensorId(MHalVpeSensorID_e eSnrPadId, MI_U32 *pu32CurSnrId, MI_U8 u8ZoomSnrId);

MI_S32 MI_ISP_DRVCFG_GetSensorMaxFps(MHalVpeSensorID_e eSnrPadId, MI_U32 *pu32MaxFps);

MI_S32 MI_ISP_DRVCFG_SetAck(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

MI_S32 MI_ISP_DRVCFG_SetSTA(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

MI_S32 MI_ISP_DRVCFG_SetPDAF(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);

MI_S32 MI_ISP_DRVCFG_NextFramePts(MI_ISP_IMPL_DevRes_t *pstDevRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes);

MI_S32 MI_ISP_DRVCFG_ProcessCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ);

MI_S32 MI_ISP_DRVCFG_IspNotifyDone(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes);

MI_S32 MI_ISP_DRVCFG_WaitDone(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ);

MI_U16 MI_ISP_DRVCFG_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf);

MI_S32 MI_ISP_DRVCFG_VifMask(MI_U32 u32VifDevId, MI_BOOL bMask);

MI_S32 MI_ISP_DRVCFG_SwitchSensor(MHalVpeSensorID_e eSnrBindId, MI_U32 u32ZoomSnrId);

MI_S32 MI_ISP_DRVCFG_CreateInstance(MI_U32 u32MhalDevId, MI_U32 u32MhalChnId, MI_ISP_ChannelAttr_t *pstChAttr, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_U32 u32SnrFlag);

MI_S32 MI_ISP_DRVCFG_DestroyInstance(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes);

MI_S32 MI_ISP_DRVCFG_LdcPrepare(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassInputRes_t *pstInputRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_ISP_DRVCFG_LdcProcess(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_ISP_DRVCFG_LdcReset(MI_ISP_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_ISP_DRVCFG_LdcBarrier(MI_ISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ);

MI_S32 MI_ISP_DRVCFG_LdcNotifyDone(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask);

MI_S32 MI_ISP_DRVCFG_LdcStitchBarrier(MI_ISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ);

MI_S32 MI_ISP_DRVCFG_VifInputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask);

MI_S32 MI_ISP_DRVCFG_InputCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_ISP_IMPL_PassInputRes_t *pstInputRes);

MI_S32 MI_ISP_DRVCFG_GetSensorId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_U8 *pu8SensorPadId);

MI_S32 MI_ISP_DRVCFG_SetModParamsToSys(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_ISP_IMPL_PassCommonRes_t *MI_ISP_PASS_GetPassCommonRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId);

MI_BOOL MI_ISP_PASS_IsSkip(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId);

MI_U32 MI_ISP_PASS_OnGetInputPortNum(void);

MI_U32 MI_ISP_PASS_GetOutputPortNum(void);

MI_U8 MI_ISP_PASS_OnGetCurPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChnId, MI_U8 u8CurPassId, MI_U8 u8PrevOutputPassId, void *pUsrData);

MI_U8 MI_ISP_PASS_OnGetCurPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChnId, MI_U8 u8CurPassId, MI_U8 u8NextInputPassId, void *pUsrData);

MI_S32 MI_ISP_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);

MI_BOOL MI_ISP_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData);

MI_S32 MI_ISP_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);

MI_U32 MI_ISP_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);

MI_U32 MI_ISP_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);

MI_S32 MI_ISP_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData);

MI_S32 MI_ISP_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData);

MI_S32 MI_ISP_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);

MI_S32 MI_ISP_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);

mi_sys_PassSkipMode_e MI_ISP_PASS_PrePassOnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData);

MI_S32 MI_ISP_PASS_Lock(MI_U32 devId, MI_U32 chnId);

MI_S32 MI_ISP_PASS_UnLock(MI_U32 devId, MI_U32 chnId);

MI_S32 MI_ISP_PASS_OnBarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData);

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);

MI_S32 MI_ISP_PASS_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId, MI_U8 *u8PortId, void *pUsrData);

MI_S32 MI_ISP_PASS_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId, MI_U8 *u8PortId, void *pUsrData);

MI_U32 MI_ISP_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, void *pUsrData);

void MI_ISP_PASS_GetRealPLaneShfit(MI_ISP_IMPL_ChnRes_t *pChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes);

MI_S32 MI_ISP_PASS_ParseOutPutPortSideBandMsg(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);

void MI_ISP_PASS_SetEnqueueMsg(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_IMPL_PassId_e ePassId, MI_BOOL bEnqueue);

MI_S32 MI_ISP_PASS_GetPassOutPortRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_IMPL_PassOutputRes_t **pstPassOutputPortRes);

MI_S32 MI_ISP_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);

MI_S32 MI_ISP_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);

mi_sys_PassSkipMode_e MI_ISP_PASS_PostPassOnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData);

MI_S32 MI_ISP_PASS_AllotPlaneIndex(MI_ISP_IMPL_DevRes_t *pstMainDevRes, MI_ISP_CHANNEL chnId, MI_U32 u32SensorBindId);

MI_S32 MI_ISP_PASS_GetSubChnResFromPlaneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx, MI_ISP_IMPL_SubChnRes_t **pstSubChnRes);

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData);

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPrepareOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

mi_sys_TaskStatus_e MI_ISP_PASS_OnEnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);

MI_S32 MI_ISP_PASS_CalcOutputAllocSize(MI_SYS_WindowRect_t *pstOrgRect, MI_SYS_WindowRect_t *pstDstRect, MI_U32 u32MultiNum, MI_ISP_IMPL_BufLayout_e eIspBufLayout);

void *MI_ISP_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);

MS_S32 MI_ISP_IMPL_MiSysFree(MHAL_ISP_DEV devId, MS_PHYADDR phyAddr);

MS_S32 MI_ISP_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size);

void MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr);

MS_S32 MI_ISP_IMPL_MiSysAlloc(MHAL_ISP_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);

MI_S32 MI_ISP_IMPL_LockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo);

MI_S32 MI_ISP_IMPL_UnLockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo);

void *_MI_ISP_IMPL_TransIspUserBufToKernel(void *puser);

MI_ISP_IMPL_IqApiBuffHashEntry_t *_MI_ISP_IMPL_FindIqApiBuffHashEntry(void *puser);

int mhal_isp_insmod(void);

void mhal_isp_rmmod(void);

MI_S32 MI_ISP_IMPL_FreeAllIQDataBuf(void);

MI_S32 MI_ISP_IMPL_InitCus3a(MI_ISP_DEV devId);

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAE(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn);

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAWB(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn);

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAF(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn);

MI_S32 MI_ISP_IMPL_Cus3aCondUpdate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable);

MI_S32 MI_ISP_IMPL_Cus3aCondWait(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable, MI_U32 u32TimeWait);

MI_S32 MI_ISP_IMPL_Cus3aTriggerEvent(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable);

MI_S32 MI_ISP_TRANS_FuncToPassId(MI_ISP_IMPL_FuncNode_e eFuncNode, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e *pePassId);

MI_S32 MI_ISP_TRANS_SegToFuncNodeMaskAndSkipPass(MHalIspSegPos_e eFromSeg, MHalIspSegPos_e eToSeg, MI_ISP_CustSegMode_e eSegMode, MI_ISP_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_ISP_TRANS_RotToMhalType(MI_ISP_ChnParam_t *pstIspChnParam, MHalVpeIspRotationType_e *peMhalIspRotType);

MI_S32 MI_ISP_TRANS_PixelFormatToBayerBitId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode);

MI_S32 MI_ISP_TRANS_PixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_DataPrecision_e *peMiPre);

MI_U32 MI_ISP_TRANS_PixelToBit(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 u32FbcEnable, MI_U8 *pu8XOffsetAlign, MI_U32 *pu32PixelBit);

MI_S32 MI_ISP_TRANS_SensorBindIdToMhal(MI_ISP_BindSnrId_e eSensorBindId, MHalVpeSensorID_e *peMhalSnrBindId);

MI_S32 MI_ISP_TRANS_GetMhalInputSensorBind(MI_U32 u32SnrFlag, MHalVpeSensorID_e eSensorBindId, MHalVpeSensorID_e *peSensorBind);

MI_S32 MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(MHalVpeSensorID_e eSnrBindId, MHal_SNR_PAD_ID_e *peMhalSnrBindId);

MI_S32 MI_ISP_TRANS_PortToWaitDoneNote(MI_ISP_IMPL_OutputPortId_e ePortId, MHalIspSegPos_e eLastSegPos, MI_BOOL bForceSeg1HdrOut, CommonIspWaitDoneNode_e *peWaitDone);

MI_S32 MI_ISP_TRANS_OverlapToOffset(MI_ISP_Overlap_e eOverlap, MI_U32 *pu32Offset);

MI_S32 MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo);

MI_S32 MI_ISP_TRANS_GetMhalInputMode(MI_ISP_CustSegMode_e eCustSegMode, MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e eInputPixel, MHalIspTopInputMode_e *peInput);

MI_S32 MI_ISP_TRANS_BindTypeToFrameType(MI_U16 u16BindMode, MI_SYS_FrameData_PhySignalType *pePhylayoutType);

MI_S32 MI_ISP_TRANS_VifMateInfoToMhalType(MI_U32 u32MetaDataTypeMask, MHalVpeIspPdafMode_e *peMhalPDAFMode, MI_U8 *pu8MhalSTAModeMask);

MI_S32 MI_ISP_TRANS_LayOutToExtDmaType(MI_SYS_FrameData_PhySignalType ePhylayoutType, MHalVpeIspWDMAType_e *peExtDmaType);

MI_S32 MI_ISP_TRANS_FrameInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstBufInfo, MI_ISP_IMPL_BuffInfo_t *pstBuffInfo);

MI_S32 MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_ISP_TRANS_MhalChnIdToSubChnId(MI_ISP_IMPL_ChnRes_t *pstMainChnRes, MI_U32 u32MhalDevId, MI_U32 u32MhalChnId, MI_U32 *pu32SubChnId);

void *MI_ISP_DEBUG_DumpTaskThread(void *param);

MI_S32 MI_ISP_DEBUG_CallBackEnterFuncDbg(MI_ISP_IMPL_DbgCBFunc_t *pstPerfStatInfo);

MI_S32 MI_ISP_DEBUG_PrepareInputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_TaskPrepareRes_e *pePrePareTaskStatus);

MI_S32 MI_ISP_DEBUG_PrepareOutTaskMetaInfo(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskPrepareRes_e *pePrePareTaskStatus);

MI_S32 MI_ISP_DEBUG_EnqueTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus);

MI_S32 MI_ISP_DEBUG_BarrierInputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes);

MI_S32 MI_ISP_DEBUG_CheckInputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus);

MI_S32 MI_ISP_DEBUG_DequeInputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask);

MI_S32 MI_ISP_DEBUG_DequeOutputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_ISP_DEBUG_DumpCmdqTimeOutInfo(MI_ISP_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_ISP_DEBUG_CheckOutputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

void MI_ISP_MODPARAM_ModuleDbgParamPrint(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr);

MI_S32 MI_ISP_MODPARAM_HWOutPortDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr);

MI_S32 MI_ISP_MODPARAM_DevDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr);

MI_S32 MI_ISP_MODPARAM_ModuleDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr);

MI_S32 MI_ISP_MODPARAM_ModuleDbgInit(void);

MI_S32 MI_ISP_MODPARAM_ModuleDbgDeInit(void);

#endif
