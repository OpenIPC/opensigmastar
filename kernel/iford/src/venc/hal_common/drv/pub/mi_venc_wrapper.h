#ifndef _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_VENC_WRAPPER_H_
#define _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_VENC_WRAPPER_H_

#include "mhal_common.h"
#include "../../../mi_venc_core.h"
#include "../../../mi_venc_drvcfg.h"
#include "../../hal/common/inc/mhve_def.h"

MS_S32 MI_VENC_WRAPPER_DriverProbe(void);

MS_S32 MI_VENC_WRAPPER_DriverRemove(void);

int _DrvVencProcShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData);

int _DrvVencProcShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask);

void MI_VENC_Wrapper_Venc50ProcShowVcoreClk(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_Venc50ProcWriteVcoreClk(uint32 u32DevId, uint32 u32ClkRate);

void MI_VENC_Wrapper_Venc50ProcShowRiscvClk(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_Venc50ProcWriteRiscvClk(uint32 u32DevId, uint32 u32ClkRate);

void MI_VENC_Wrapper_Venc50ProcShowExlog(PROC_PRINT pFunc, void *pHandle, void *pPriv);

int MI_VENC_Wrapper_Venc50ProcWriteRamlog(uint8 *u8TempTag, uint32 u328DumpRamCtrl, uint8 *u8Path);

int MI_VENC_Wrapper_Venc50ProcWriteRclog(uint8 *u8TempTag, uint32 u32Enable, uint32 u32RcLogCtxNum);

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteMultiRingEntryLog(uint8 *u8TempTag, uint32 u32Enable);

void MI_VENC_Wrapper_Venc50ProcShowLogCtl(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_Venc50ProcWriteLogCtl(uint32 u32LogLevel);

void MI_VENC_Wrapper_Venc50ProcShowVenParaCfgPath(PROC_PRINT pFunc, void *pHandle, void *pPriv);

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteVenParaCfgUpdatePath(uint32 u32DevId, uint32 u32CtxId, uint8 *u8TempTag, uint8 *u8Path);

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteVenParaCfgOutputPath(uint32 u32DevId, uint32 u32CtxId, uint8 *u8TempTag, uint8 *u8Path);

void MI_VENC_Wrapper_ShowJpeClock(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_SetJpeClock(uint32 u32DevId, uint32 u32Rate);

MS_S32 MI_VENC_Wrapper_SetParamDefloat(MHAL_VENC_INST_HANDLE pstInstHandle, MS_U8 u8DefloatLevel);

MS_S32 MI_VENC_Wrapper_SetDevResetCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcResetCb);

MS_S32 MI_VENC_WrapperSetParamPenalty(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_Penalty_t *pstImplPenalty);

int32 MI_VENC_Wrapper_DebugSetProcRcParams(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_ProcDebugParams_t *pstProcDebugParams);

void MI_VENC_Wrapper_SetModParam(void);

MS_S32 MI_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);

MS_S32 MI_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_VENC_Wrapper_Suspend(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_VENC_Wrapper_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType, MI_U32 u32InstId);

MS_S32 MI_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf);

MS_S32 MI_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet);

MS_S32 MI_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf);

MS_S32 MI_VENC_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InstanceStatus_e *penStatus);

MS_S32 MI_VENC_Wrapper_SetDevMmaCb(MS_U32 u32DevId, MI_VENC_DRVCFG_DevConfig_t *pstDevCfg);

MS_S32 MI_VENC_Wrapper_SetDevIsrCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcIsrCb);

MS_S32 MI_VENC_Wrapper_SetDevClk(MS_U32 u32DevId, MS_U32 u32ClkRate, MS_U32 u32ClkIdx);

MS_S32 MI_VENC_Wrapper_GetDevCmdqBufLen(MS_U32 *pu32CmdqBufLen);

MS_S32 MI_VENC_wrapper_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam);

MS_S32 MI_VENC_wrapper_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_VENC_Wrapper_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat);

MS_S32 MI_VENC_Wrapper_SetProfile(MHAL_VENC_INST_HANDLE pstInstHandle, MS_U32 u32Profile);

MS_S32 MI_VENC_Wrapper_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect);

MS_S32 MI_VENC_Wrapper_SetTrans(MHAL_VENC_INST_HANDLE pstInstHandle, MS_S32 s32CbQpOffset, MS_S32 s32CrQpOffset);

MS_S32 MI_VENC_Wrapper_SetDblk(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstParam);

MS_S32 MI_VENC_Wrapper_SetVui(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstParam);

MS_S32 MI_VENC_Wrapper_SetParamRef(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_ParamRef_t *pVEncRef);

MS_S32 MI_VENC_Wrapper_SetSplitCtl(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_ParamSplit_t *pstSliceSplit);

MI_S32 MI_VENC_Wrapper_SetParamRc(MHAL_VENC_INST_HANDLE pstInstHandle, ST_HalRcParam *pstMiRc);

MI_S32 MI_VENC_Wrapper_SetParamRcAdvance(MHAL_VENC_INST_HANDLE pstInstHandle, ST_HalRcParam *pVEncParamRcInfo);

MS_S32 MI_VENC_Wrapper_SetInputMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InputMode_e eInputMode);

MS_S32 MI_VENC_Wrapper_SetRealTimeFps(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32SourceRealtimeFps);

MI_S32 MI_VENC_Wrapper_SetRecRefRing(MHAL_VENC_INST_HANDLE pstInstHandle, MI_BOOL bRecRefRingEnable);

MS_S32 MI_VENC_Wrapper_SetIntraRefresh(MHAL_VENC_INST_HANDLE pstInstHandle, ST_HalIntraRefresh *pstVEncIntraRefreshCfg);

MI_S32 MI_VENC_Wrapper_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstVEncFrameCfg);

MS_S32 MI_VENC_Wrapper_SetRoiCfg(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_RoiMode_e eRoiMode, void *pstParam);

MS_S32 MI_VENC_Wrapper_SetCustomerMapBuffer(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_CORE_CustMap_t stCustMap);

MS_S32 MI_VENC_Wrapper_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode);

MI_S32 MI_VENC_Wrapper_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstVencUserData);

MI_S32 MI_VENC_Wrapper_SetBindNextInst(MHAL_VENC_INST_HANDLE pstInstHandle, MS_BOOL bBind, MHAL_VENC_INST_HANDLE phNextInst);

MS_S32 MI_VENC_Wrapper_SetParamDeflicker(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_DeBreathCfg_t *pstVencDeflicker);

MS_S32 MI_VENC_Wrapper_GetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);

MS_S32 MI_VENC_Wrapper_GetNextFrameAttr(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_NextFrameAttr_t *pstVEncFrmAttr);

MS_S32 MI_VENC_Wrapper_SetDevMaxRes(MS_U32 u32DevId, MI_VENC_IMPL_Dev_e eType, MS_U32 u32MaxWidth, MS_U32 u32MaxHeight);

MS_S32 MI_VENC_Wrapper_DevPreReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_PreResetResult_e *pePreResetResult);

MS_S32 MI_VENC_Wrapper_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_ResetResult_e *peResetResult);

MS_S32 MI_VENC_Wrapper_SetParamDumpBuffer(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_DumpBuffer_t *pstDumpBuffer);

MS_S32 MI_VENC_Wrapper_SetParamScalinglist(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_Scalinglist_t *pstImplScalinglist);

MS_S32 MI_VENC_Wrapper_SetHskMode(MS_U32 u32DevId, uint8 u8EnableHskMode);

MS_S32 MI_VENC_Wrapper_SetCompRatio(MHAL_VENC_INST_HANDLE, MS_U32, MS_U32);

MS_S32 MI_VENC_Wrapper_GetHalDefaultParam(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstVencHalParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType);

MS_S32 MI_VENC_Wrapper_SetRcCfgPath(char *pu8Path);

MS_S32 MI_VENC_Wrapper_ResetFwFirmwave(MHAL_VENC_DEV_HANDLE);

extern uint32 g_u32CustAvcSps;

extern uint16 g_u16FullRangRoiQpMap;


#endif
