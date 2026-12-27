#ifndef _MI_JPE_WRAPPER_H_
#define _MI_JPE_WRAPPER_H_


#include "mhal_common.h"
#include "mhve_def.h"

void MI_JPE_WRAPPER_SetModParam(void);

MS_S32 MI_JPE_WRAPPER_DriverProbe(void);

MS_S32 MI_JPE_WRAPPER_DriverRemove(void);

void MI_JPE_WRAPPER_ShowDevClock(PROC_PRINT pFunc, void *pHandle, void *pPriv);

MS_S32 MI_JPE_WRAPPER_SetDevClk(MS_U32 u32DevId, MS_U32 u32Rate, MS_U32 u32ClkIdx);

int MI_JPE_WRAPPER_ProcShowDevInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData);

int MI_JPE_WRAPPER_ProcShowCtxInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData, uint32 u32ChannelBitMask);

MS_S32 MI_JPE_WRAPPER_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);

MS_S32 MI_JPE_WRAPPER_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_JPE_WRAPPER_Suspend(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_JPE_WRAPPER_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_JPE_WRAPPER_ForcePower(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_U8 u8On);

MS_S32 MI_JPE_WRAPPER_SetDevMmaCb(MS_U32 u32DevId, MI_VENC_DRVCFG_DevConfig_t *pstDevCfg);

MS_S32 MI_JPE_WRAPPER_SetDevIsrCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcIsrCb);

MS_S32 MI_JPE_WRAPPER_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_Reset_t *pstReset);

MS_S32 MI_JPE_WRAPPER_GetDevCmdqBufLen(MS_U32 *pu32CmdqBufLen);

MS_S32 MI_JPE_WRAPPER_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType, MI_U32 u32InstId);

MS_S32 MI_JPE_WRAPPER_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle);

MI_S32 MI_JPE_WRAPPER_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstUserData);

MI_S32 MI_JPE_WRAPPER_SetRestartInterval(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_JPE_DEFS_EncParams_t *pstJpeUserParams);

MI_S32 MI_JPE_WRAPPER_SetParamRc(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_JPE_DEFS_EncParams_t *pstJpeUserParams);

MS_S32 MI_JPE_WRAPPER_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat);

MS_S32 MI_JPE_WRAPPER_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect);

MS_S32 MI_JPE_WRAPPER_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode);

MS_S32 MI_JPE_WRAPPER_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam);

MS_S32 MI_JPE_WRAPPER_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle);

MI_S32 MI_JPE_WRAPPER_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstFrameCfg);

MI_S32 MI_JPE_WRAPPER_SetJpeIfbc(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U8 u8Enable, MI_U32 u32TargetSize);

MI_S32 MI_JPE_WRAPPER_SetJpeRoi(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_RoiMode_e eRoiMode, void *pCfg);

MS_S32 MI_JPE_WRAPPER_ReleaseFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_Buffer_t *pstBuffer);

MS_S32 MI_JPE_WRAPPER_GetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);

MS_S32 MI_JPE_WRAPPER_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf);

MS_S32 MI_JPE_WRAPPER_BarrierOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_JPE_WRAPPER_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet);

MS_S32 MI_JPE_WRAPPER_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf);

MS_S32 MI_JPE_WRAPPER_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_JPE_WRAPPER_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam);

MS_S32 MI_JPE_WRAPPER_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_CheckStatus_t *pstCheckStatus);

#endif
