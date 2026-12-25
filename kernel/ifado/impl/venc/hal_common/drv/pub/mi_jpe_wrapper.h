#ifndef _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_JPE_WRAPPER_H_
#define _IMPL_VENC_HAL_COMMON_DRV_PUB_MI_JPE_WRAPPER_H_

#include "../../../../common/hal_common/mhal_common.h"
#include "../../../mi_venc_core.h"
#include "../../../mi_venc_drvcfg.h"
#include "../../hal/common/inc/mhve_def.h"

void MI_JPE_Wrapper_SetModParam(void);

MS_S32 MI_JPE_WRAPPER_DriverProbe(void);

MS_S32 MI_JPE_WRAPPER_DriverRemove(void);

int _DrvJpeProcShowDevInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData);

int _DrvJpeProcShowCtxInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData, uint32 u32ChannelBitMask);

MS_S32 MI_JPE_Wrapper_CreateDevice(MS_U32, MHAL_VENC_DEV_HANDLE *);

MS_S32 MI_JPE_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE);

MS_S32 MI_JPE_Wrapper_Suspend(MHAL_VENC_DEV_HANDLE);

MS_S32 MI_JPE_Wrapper_Resume(MHAL_VENC_DEV_HANDLE);

MS_S32 MI_JPE_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE, MHAL_VENC_INST_HANDLE *, MI_VENC_IMPL_Dev_e, MI_U32);

MS_S32 MI_JPE_Wrapper_DestroyInstance(MHAL_VENC_INST_HANDLE);

MS_S32 MI_JPE_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InOutBuf_t *);

MS_S32 MI_JPE_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_EncResult_t *);

MS_S32 MI_JPE_Wrapper_EncodeCancel(MHAL_VENC_INST_HANDLE);

MS_S32 MI_JPE_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE, MI_VENC_IMPL_AddOutBuf_t *);

MS_S32 MI_JPE_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InstanceStatus_e *);

MS_S32 MI_JPE_Wrapper_BarrierOneFrame(MHAL_VENC_INST_HANDLE);

MS_S32 MI_JPE_Wrapper_ReleaseFrame(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_Buffer_t *);

MS_S32 MI_JPE_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InternalBuf_t *);

MS_S32 MI_JPE_Wrapper_SetDevMmaCb(MS_U32, MI_VENC_DRVCFG_DevConfig_t *);

MS_S32 MI_JPE_Wrapper_SetDevIsrCb(MHAL_VENC_DEV_HANDLE, void *);

MS_S32 MI_JPE_Wrapper_SetDevClk(MS_U32, MS_U32, MS_U32);

MS_S32 MI_JPE_Wrapper_GetDevCmdqBufLen(MS_U32 *);

MS_S32 MI_JPE_Wrapper_StreamOn(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_InternalBuf_t *);

MS_S32 MI_JPE_Wrapper_StreamOff(MHAL_VENC_INST_HANDLE);

MS_S32 MI_JPE_Wrapper_SetResolution(MHAL_VENC_INST_HANDLE, MI_U32, MI_U32, MI_SYS_PixelFormat_e);

MS_S32 MI_JPE_Wrapper_SetCrop(MHAL_VENC_INST_HANDLE, MI_VENC_Rect_t *);

MS_S32 MI_JPE_Wrapper_SetFrameConfig(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_FrameCfg_t *);

MS_S32 MI_JPE_Wrapper_SetInputCompressMode(MHAL_VENC_INST_HANDLE, MI_SYS_CompressMode_e);

MI_S32 MI_JPE_Wrapper_SetUserData(MHAL_VENC_INST_HANDLE, MI_VENC_IMPL_UserData_t *);

MS_S32 MI_JPE_Wrapper_GetResolution(MHAL_VENC_INST_HANDLE, MI_U32 *, MI_U32 *);

MS_S32 MI_JPE_Wrapper_DevReset(MHAL_VENC_DEV_HANDLE, MI_VENC_IMPL_ResetResult_e *);

MI_S32 MI_JPE_Wrapper_SetParamRc(MHAL_VENC_INST_HANDLE, ST_JpeEncParams *);

MI_S32 MI_JPE_Wrapper_SetRestartInterval(MHAL_VENC_INST_HANDLE, ST_JpeEncParams *);

#endif
