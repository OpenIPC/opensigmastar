#ifndef _MI_VENC_WRAPPER_H_
#define _MI_VENC_WRAPPER_H_


#include "mhal_common.h"
#include "mhve_def.h"
#include "mi_common_datatype.h"

void MI_VENC_WRAPPER_SetModParam(void);

MS_S32 MI_VENC_WRAPPER_DriverProbe(void);

MS_S32 MI_VENC_WRAPPER_DriverRemove(void);

int MI_VENC_WRAPPER_ProcShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData);

int MI_VENC_WRAPPER_ProcShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask);

void MI_VENC_WRAPPER_Venc50ProcShowVcoreClk(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_WRAPPER_Venc50ProcWriteVcoreClk(uint32 u32DevId, uint32 u32ClkRate);

void MI_VENC_WRAPPER_Venc50ProcShowVenParaCfgPath(PROC_PRINT pFunc, void *pHandle, void *pPriv);

MI_S32 MI_VENC_WRAPPER_Venc50ProcWriteVenParaCfgUpdatePath(MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *u8RcCfg, MI_U8 *u8VenParaPath);

int32 MI_VENC_WRAPPER_Venc50ProcWriteVenParaCfgOutputPath(uint32 u32DevId, uint32 u32ChnId, uint8 *u8RcCfg, uint8 *u8Path);

MS_S32 MI_VENC_WRAPPER_SetRcCfgPath(MS_U8 *pu8RcCfgPath);

MS_S32 MI_VENC_WRAPPER_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam);

MS_S32 MI_VENC_WRAPPER_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_VENC_WRAPPER_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat);

MS_S32 MI_VENC_WRAPPER_SetCompRatio(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32YBuffRatio, MI_U32 u32UvBuffRatio);

MS_S32 MI_VENC_WRAPPER_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect);

MS_S32 MI_VENC_WRAPPER_SetParamRef(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_ParamRef_t *pVEncRef);

MI_S32 MI_VENC_WRAPPER_SetParamRc(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_VENC_COMMON_RcParam_t *pstMiRc);

MI_S32 MI_VENC_WRAPPER_SetParamRcAdvance(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_VENC_COMMON_RcParam_t *pVEncParamRcInfo);

MI_S32 MI_VENC_WRAPPER_SetRecRefRing(MHAL_VENC_INST_HANDLE pstInstHandle, MI_BOOL bRecRefRingEnable);

MI_S32 MI_VENC_WRAPPER_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstVEncFrameCfg);

MI_S32 MI_VENC_WRAPPER_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstVencUserData);

MI_S32 MI_VENC_WRAPPER_SetBindNextInst(MHAL_VENC_INST_HANDLE pstInstHandle, MS_BOOL bBind, MHAL_VENC_INST_HANDLE phNextInst);

MI_S32 MI_VENC_WRAPPER_SetBindNextInst2(MHAL_VENC_INST_HANDLE pstInstHandle, MS_BOOL bBind, MI_VENC_DRVCFG_SetBindNextInst_t *pstSetBindNextInst);

MS_S32 MI_VENC_WRAPPER_SetProfile(MHAL_VENC_INST_HANDLE pstInstHandle, MS_U32 u32Profile);

MS_S32 MI_VENC_WRAPPER_SetDevClk(MS_U32 u32DevId, MS_U32 u32ClkRate, MS_U32 u32ClkIdx);

MS_S32 MI_VENC_WRAPPER_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);

MS_S32 MI_VENC_WRAPPER_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_VENC_WRAPPER_Suspend(MHAL_VENC_DEV_HANDLE pstDevHandle);

void MI_VENC_WRAPPER_ResetFwFirmwave(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_VENC_WRAPPER_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_VENC_WRAPPER_SetDevMmaCb(MS_U32 u32DevId, MI_VENC_DRVCFG_DevConfig_t *pstDevCfg);

MS_S32 MI_VENC_WRAPPER_SetRgnSize(MS_U32 u32DevId, MS_U32 u32RgnBufSize);

MS_S32 MI_VENC_WRAPPER_SetVui(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstParam);

MS_S32 MI_VENC_WRAPPER_SetParamDeflicker(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_DeBreathCfg_t *pstVencDeflicker);

MS_S32 MI_VENC_WRAPPER_SetDevIsrCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcIsrCb);

MS_S32 MI_VENC_WRAPPER_SetDevMaxRes(MS_U32 u32DevId, MI_VENC_IMPL_Dev_e eType, MS_U32 u32MaxWidth, MS_U32 u32MaxHeight);

MS_S32 MI_VENC_WRAPPER_DevPreReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_PreResetResult_e *pePreResetResult);

MS_S32 MI_VENC_WRAPPER_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_Reset_t *pstReset);

MS_S32 MI_VENC_WRAPPER_GetDevCmdqBufLen(MS_U32 *pu32CmdqBufLen);

MS_S32 MI_VENC_WRAPPER_GetEncTask(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstTaskInfo);

MS_S32 MI_VENC_WRAPPER_GetRgnBufAddr(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_Buffer_t *pstBuf);

MS_S32 MI_VENC_WRAPPER_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType, MI_U32 u32InstId);

MS_S32 MI_VENC_WRAPPER_DestoryInstance(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_VENC_WRAPPER_SetIntraRefresh(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_VENC_COMMON_IntraRefresh_t *pstVEncIntraRefreshCfg);

MS_S32 MI_VENC_WRAPPER_SetDblk(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstParam);

MS_S32 MI_VENC_WRAPPER_SetSplitCtl(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_ParamSplit_t *pstSliceSplit);

MS_S32 MI_VENC_WRAPPER_SetTrans(MHAL_VENC_INST_HANDLE pstInstHandle, MS_S32 s32CbQpOffset, MS_S32 s32CrQpOffset);

MS_S32 MI_VENC_WRAPPER_SetRealTimeFps(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32SourceRealtimeFps);

MS_S32 MI_VENC_WRAPPER_SetInputMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InputMode_e eInputMode);

MS_S32 MI_VENC_WRAPPER_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode);

MS_S32 MI_VENC_WRAPPER_GetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);

MS_S32 MI_VENC_WRAPPER_SetHskMode(MS_U32 u32DevId, uint8 u8EnableHskMode);

MS_S32 MI_VENC_WRAPPER_GetNextFrameAttr(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_NextFrameAttr_t *pstVEncFrmAttr);

MS_S32 MI_VENC_WRAPPER_ReleaseFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_Buffer_t *pstBuffer);

MS_S32 MI_VENC_WRAPPER_ResumeBspWritePtr(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U64 u64phyAddress);

MS_S32 MI_VENC_WRAPPER_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf);

MS_S32 MI_VENC_WRAPPER_GetHalDefaultParam(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstVencHalParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType);

MS_S32 MI_VENC_WRAPPER_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet);

MS_S32 MI_VENC_WRAPPER_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf);

MS_S32 MI_VENC_WRAPPER_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_CheckStatus_t *pstCheckStatus);

MS_S32 MI_VENC_WRAPPER_SetParamDumpBuffer(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_DumpBuffer_t *pstDumpBuffer);

MS_S32 MI_VENC_WRAPPER_SetParamScalinglist(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_Scalinglist_t *pstImplScalinglist);

void MI_VENC_WRAPPER_Venc50ProcShowExlog(PROC_PRINT pFunc, void *pHandle, void *pPriv);

int MI_VENC_WRAPPER_Venc50ProcWriteDumplog(uint8 *u8TempTag, uint8 u8UartEn, uint8 u8DumpLog);

int MI_VENC_WRAPPER_Venc50ProcWriteRamlog(uint8 *u8TempTag, uint32 u328DumpRamCtrl, uint8 *u8Path);

int MI_VENC_WRAPPER_Venc50ProcWriteMultiRingEntryLog(uint8 *u8TempTag, uint32 u32Enable);

int MI_VENC_WRAPPER_Venc50ProcWriteRclog(uint8 *u8TempTag, uint32 u32Enable, uint32 u32RcLogCtxNum);

#endif
