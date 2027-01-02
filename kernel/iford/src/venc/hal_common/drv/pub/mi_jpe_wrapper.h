#ifndef _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_JPE_WRAPPER_H_
#define _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_JPE_WRAPPER_H_

#include "mhal_common.h"
#include "../../../mi_venc_core.h"
#include "../../../mi_venc_drvcfg.h"
#include "../../hal/common/inc/mhve_def.h"

void MI_JPE_Wrapper_SetModParam(void);

MS_S32 MI_JPE_WRAPPER_DriverProbe(void);

MS_S32 MI_JPE_WRAPPER_DriverRemove(void);

int _DrvJpeProcShowDevInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData);

int _DrvJpeProcShowCtxInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData, uint32 u32ChannelBitMask);

MS_S32 MI_JPE_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);

MS_S32 MI_JPE_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_JPE_Wrapper_Suspend(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_JPE_Wrapper_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle);

MS_S32 MI_JPE_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType, MI_U32 u32InstId);

MS_S32 MI_JPE_Wrapper_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_JPE_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf);

MS_S32 MI_JPE_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet);

MS_S32 MI_JPE_Wrapper_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_JPE_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf);

MS_S32 MI_JPE_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InstanceStatus_e *peEnStatus);

MS_S32 MI_JPE_Wrapper_BarrierOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_JPE_Wrapper_ReleaseFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_Buffer_t *pstBuffer);

MS_S32 MI_JPE_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam);

MS_S32 MI_JPE_Wrapper_SetDevMmaCb(MS_U32 u32DevId, MI_VENC_DRVCFG_DevConfig_t *pstDevCfg);

MS_S32 MI_JPE_Wrapper_SetDevIsrCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcIsrCb);

MS_S32 MI_JPE_Wrapper_SetDevClk(MS_U32 u32DevId, MS_U32 u32ClkRate, MS_U32 u32ClkIdx);

MS_S32 MI_JPE_Wrapper_GetDevCmdqBufLen(MS_U32 *pu32CmdqBufLen);

MS_S32 MI_JPE_Wrapper_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam);

MS_S32 MI_JPE_Wrapper_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle);

MS_S32 MI_JPE_Wrapper_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat);

MS_S32 MI_JPE_Wrapper_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect);

MI_S32 MI_JPE_Wrapper_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstFrameCfg);

MS_S32 MI_JPE_Wrapper_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode);

MI_S32 MI_JPE_Wrapper_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstUserData);

MS_S32 MI_JPE_Wrapper_GetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight);

MS_S32 MI_JPE_Wrapper_ForcePower(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_U8 u8On);

MS_S32 MI_JPE_Wrapper_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_ResetResult_e *peResetResult);

MI_S32 MI_JPE_Wrapper_SetParamRc(MHAL_VENC_INST_HANDLE pstInstHandle, ST_JpeEncParams *pstJpeUserParams);

MI_S32 MI_JPE_Wrapper_SetRestartInterval(MHAL_VENC_INST_HANDLE pstInstHandle, ST_JpeEncParams *pstJpeUserParams);

#endif
