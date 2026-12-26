#ifndef _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_VENC_WRAPPER_H_
#define _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_VENC_WRAPPER_H_

#include "../../../../common/hal_common/mhal_common.h"
#include "../../../mi_venc_core.h"
#include "../../../mi_venc_drvcfg.h"
#include "../../hal/common/inc/mhve_def.h"

MS_S32 MI_VENC_WRAPPER_DriverProbe(void);

MS_S32 MI_VENC_WRAPPER_DriverRemove(void);

int _DrvVencProcShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData);

int _DrvVencProcShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask);

void MI_VENC_Wrapper_Venc50ProcShowVcoreClk(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_Venc50ProcWriteVcoreClk(uint32 u32DevId, uint32 u32ClkRate);

void MI_VENC_Wrapper_Venc50ProcShowExlog(PROC_PRINT pFunc, void *pHandle, void *pPriv);

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteRamlog(uint8 *u8TempTag, uint32 u328DumpRamCtrl, uint8 *u8Path);

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteRclog(uint8 *u8TempTag, uint32 u32Enable, uint32 u32RcLogCtxNum);

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteMultiRingEntryLog(uint8 *u8TempTag, uint32 u32Enable);

void MI_VENC_Wrapper_Venc50ProcShowLogCtl(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_Venc50ProcWriteLogCtl(uint32 u32LogLevel);

void MI_VENC_Wrapper_Venc50ProcShowVenParaCfgPath(PROC_PRINT pFunc, void *pHandle, void *pPriv);

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteVenParaCfgUpdatePath(uint32 u32DevId, uint32 u32CtxId, uint8 *u8TempTag, uint8 *u8Path);

MI_S32 MI_VENC_Wrapper_Venc50ProcWriteVenParaCfgOutputPath(uint32 u32DevId, uint32 u32CtxId, uint8 *u8TempTag, uint8 *u8Path);

void MI_VENC_Wrapper_ShowJpeClock(PROC_PRINT pFunc, void *pHandle, void *pPriv);

void MI_VENC_Wrapper_SetJpeClock(uint32 u32DevId, uint32 u32Rate);

void MI_VENC_Wrapper_SetModParam(void);

MS_S32 MI_VENC_Wrapper_CreateDevice(MS_U32, MHAL_VENC_DEV_HANDLE *);

MS_S32 MI_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE);

MS_S32 MI_VENC_Wrapper_Suspend(MHAL_VENC_DEV_HANDLE);

MS_S32 MI_VENC_Wrapper_Resume(MHAL_VENC_DEV_HANDLE);

MS_S32 MI_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE, MHAL_VENC_INST_HANDLE *, MI_VENC_IMPL_Dev_e, MI_U32);

MS_S32 MI_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE);

MS_S32 MI_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InOutBuf_t *);

MS_S32 MI_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_EncResult_t *);

MS_S32 MI_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE, MI_VENC_IMPL_AddOutBuf_t *);

MS_S32 MI_VENC_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InstanceStatus_e *);

MS_S32 MI_VENC_Wrapper_SetDevMmaCb(MS_U32, MI_VENC_DRVCFG_DevConfig_t *);

MS_S32 MI_VENC_Wrapper_SetDevIsrCb(MHAL_VENC_DEV_HANDLE, void *);

MS_S32 MI_VENC_Wrapper_SetDevClk(MS_U32, MS_U32, MS_U32);

MS_S32 MI_VENC_Wrapper_GetDevCmdqBufLen(MS_U32 *);

MS_S32 MI_VENC_wrapper_StreamOn(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InternalBuf_t *);

MS_S32 MI_VENC_wrapper_StreamOff(MHAL_VENC_INST_HANDLE);

MS_S32 MI_VENC_Wrapper_SetResolution(MHAL_VENC_INST_HANDLE, MI_U32, MI_U32, MI_SYS_PixelFormat_e);

MS_S32 MI_VENC_Wrapper_SetProfile(MHAL_VENC_INST_HANDLE, MS_U32);

MS_S32 MI_VENC_Wrapper_SetCrop(MHAL_VENC_INST_HANDLE, MI_VENC_Rect_t *);

MS_S32 MI_VENC_Wrapper_SetTrans(MHAL_VENC_INST_HANDLE, MS_S32, MS_S32);

MS_S32 MI_VENC_Wrapper_SetDblk(MHAL_VENC_INST_HANDLE, void *);

MS_S32 MI_VENC_Wrapper_SetVui(MHAL_VENC_INST_HANDLE, void *);

MS_S32 MI_VENC_Wrapper_SetParamRef(MHAL_VENC_INST_HANDLE, MI_VENC_ParamRef_t *);

MS_S32 MI_VENC_Wrapper_SetSplitCtl(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_ParamSplit_t *);

MI_S32 MI_VENC_Wrapper_SetParamRc(MHAL_VENC_INST_HANDLE, ST_HalRcParam *);

MI_S32 MI_VENC_Wrapper_SetParamRcAdvance(MHAL_VENC_INST_HANDLE, ST_HalRcParam *);

MS_S32 MI_VENC_Wrapper_SetInputMode(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InputMode_e);

MS_S32 MI_VENC_Wrapper_SetRealTimeFps(MHAL_VENC_INST_HANDLE, MI_U32);

MI_S32 MI_VENC_Wrapper_SetRecRefRing(MHAL_VENC_INST_HANDLE, MI_BOOL);

MS_S32 MI_VENC_Wrapper_SetIntraRefresh(MHAL_VENC_INST_HANDLE, ST_HalIntraRefresh *);

MS_S32 MI_VENC_Wrapper_SetFrameConfig(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_FrameCfg_t *);

MS_S32 MI_VENC_Wrapper_SetRoiCfg(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_RoiMode_e, void *);

MS_S32 MI_VENC_Wrapper_SetCustomerMapBuffer(MHAL_VENC_INST_HANDLE, MI_VENC_CORE_CustMap_t);

MS_S32 MI_VENC_Wrapper_SetInputCompressMode(MHAL_VENC_INST_HANDLE, MI_SYS_CompressMode_e);

MI_S32 MI_VENC_Wrapper_SetUserData(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_UserData_t *);

MI_S32 MI_VENC_Wrapper_SetBindNextInst(MHAL_VENC_INST_HANDLE, MS_BOOL, MHAL_VENC_INST_HANDLE);

MS_S32 MI_VENC_Wrapper_SetParamDeflicker(MHAL_VENC_INST_HANDLE, MI_VENC_DeBreathCfg_t *);

MS_S32 MI_VENC_Wrapper_GetResolution(MHAL_VENC_INST_HANDLE, MI_U32 *, MI_U32 *);

MS_S32 MI_VENC_Wrapper_GetNextFrameAttr(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_NextFrameAttr_t *);

MS_S32 MI_VENC_Wrapper_SetDevMaxRes(MS_U32, MI_VENC_IMPL_Dev_e, MS_U32, MS_U32);

MS_S32 MI_VENC_Wrapper_DevPreReset(MHAL_VENC_DEV_HANDLE, MI_VENC_IMPL_PreResetResult_e *);

MS_S32 MI_VENC_Wrapper_DevReset(MHAL_VENC_DEV_HANDLE, MI_VENC_IMPL_ResetResult_e *);

MS_S32 MI_VENC_Wrapper_SetParamDumpBuffer(MHAL_VENC_INST_HANDLE, MHAL_VENC_IMPL_DumpBuffer_t *);

MS_S32 MI_VENC_Wrapper_SetParamScalinglist(MHAL_VENC_INST_HANDLE, MHAL_VENC_IMPL_Scalinglist_t *);

MS_S32 MI_VENC_Wrapper_SetHskMode(MS_U32, uint8);

MS_S32 MI_VENC_Wrapper_SetCompRatio(MHAL_VENC_INST_HANDLE, MS_U32, MS_U32);

MS_S32 MI_VENC_Wrapper_GetHalDefaultParam(MHAL_VENC_INST_HANDLE, void *, E_VENC_HalDefaultParamType_e);

MS_S32 MI_VENC_Wrapper_SetRcCfgPath(char *pu8Path);

MS_S32 MI_VENC_Wrapper_ResetFwFirmwave(MHAL_VENC_DEV_HANDLE);

extern uint32 g_u32CustAvcSps;

extern uint16 g_u16FullRangRoiQpMap;

extern uint8 g_u16OnlyRingChnSetBlockScl;

#endif
