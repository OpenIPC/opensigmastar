#ifndef _MI_SCL_DRVCFG_H_
#define _MI_SCL_DRVCFG_H_

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MI_SCL_DirectOsdBuf_s MI_SCL_DirectOsdBuf_t;
typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;
typedef struct MI_SCL_IMPL_ClkConfig_s MI_SCL_IMPL_ClkConfig_t;
typedef struct MI_SCL_IMPL_CommonBuffInfo_s MI_SCL_IMPL_CommonBuffInfo_t;
typedef struct MI_SCL_IMPL_DevRes_s MI_SCL_IMPL_DevRes_t;
typedef struct MI_SCL_IMPL_ModuleRes_s MI_SCL_IMPL_ModuleRes_t;
typedef struct MI_SCL_IMPL_OutputRes_s MI_SCL_IMPL_OutputRes_t;
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef struct MI_SYS_FrameData_s MI_SYS_FrameData_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

#include "cam_os_wrapper.h"
#include "hal_scl_platform.h"
#include "mhal_scl.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_scl_impl_datatype.h"
#include "mi_sys_datatype.h"

void MI_SCL_DRVCFG_TsemInit(void);

void MI_SCL_DRVCFG_TsemDeInit(void);

MI_S32 MI_SCL_DRVCFG_GetRingLineCnt(MI_U16 u16RingLineCnt, HAL_SCL_CHIP_RamType_e eRam, MI_SYS_PixelFormat_e ePixelFormat, MI_U16 u16PortBufHeight, MI_U16 *pu16RingBufHeight);

MI_S32 MI_SCL_DRVCFG_GetRingMaxWidth(MI_U16 u16RingMaxWidth, MI_SCL_HWSclId_e eHWSclId, MI_U16 *pu16RingBufWidth);

MI_S32 MI_SCL_DRVCFG_GetRealRingLineCnt(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SYS_FrameData_t *pstFrameData, MI_SCL_PORT u8PortId, MI_U16 u16BufVAlignment, MI_U16 *pu16RingBufHeight);

MI_S32 MI_SCL_DRVCFG_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect);

MI_S32 MI_SCL_DRVCFG_RequestEnableIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect, CamOsIrqHandler pfnIsr);

MI_S32 MI_SCL_DRVCFG_DisableFreeIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_S32 MI_SCL_DRVCFG_ChnAttachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_S32 MI_SCL_DRVCFG_ChnDetachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_SCL_DRVCFG_ChangeMultiChnSrc(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_CompressMode_e eCompressMode, MI_SYS_Rotate_e eRot);

MI_S32 MI_SCL_DRVCFG_InputConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo);

MI_S32 MI_SCL_DRVCFG_PreOutputDmaConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_SCL_DRVCFG_OutputAttrConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_SCL_DRVCFG_InputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo);

MI_S32 MI_SCL_DRVCFG_Process(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bRegFlip);

MHalSclIrqStatus_e MI_SCL_DRVCFG_CheckIrq(MHalSclIrq_t *pCfg);

MI_BOOL MI_SCL_DRVCFG_Suspend(MI_SCL_IMPL_DevRes_t *pstDevRes);

MI_BOOL MI_SCL_DRVCFG_Resume(MI_SCL_IMPL_ModuleRes_t *pstModRes, MI_SCL_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_SCL_DRVCFG_RgnProcess(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ);

MI_S32 MI_SCL_DRVCFG_RgnBarrier(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ);

MI_S32 MI_SCL_DRVCFG_RgnSuspend(MI_SCL_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_SCL_DRVCFG_RgnResume(MI_SCL_IMPL_DevRes_t *pstDevRes);

MI_S32 MI_SCL_DRVCFG_RgnNotifyDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_SCL_DRVCFG_RgnPassDeinit(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_SCL_DRVCFG_OsdUpdateWmFbInfo(MI_SYS_ChnPort_t *pstChnPort, MI_SCL_DirectOsdBuf_t *pstOsdBuf);

MI_S32 MI_SCL_DRVCFG_OsdClearWmFbInfo(MI_SYS_ChnPort_t *pstChnPort, MI_SCL_DirectOsdBuf_t *pstOsdBuf);

MI_S32 MI_SCL_DRVCFG_OutputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_SCL_DRVCFG_SetDevSquenceNumber(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_SCL_DRVCFG_SendMsg(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, MHalSclMessageType_e eMsgType);

MI_S32 MI_SCL_DRVCFG_WaitDone(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_U16 MI_SCL_DRVCFG_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf);

MI_S32 MI_SCL_DRVCFG_GetActiveBuff(MHalSclOutputBufferConfig_t *pstSclOutBuffConfig, MHalSclDmaPort_e enPortId);

MI_S32 MI_SCL_DRVCFG_ResetDev(MI_SCL_IMPL_DevRes_t *pstDevRes, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ);

MI_S32 MI_SCL_DRVCFG_Init(void);

MI_S32 MI_SCL_DRVCFG_DeInit(void);

MI_S32 MI_SCL_DRVCFG_ChnInit(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_SCL_DRVCFG_ChnDeInit(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_U32 MI_SCL_DRVCFG_SetClkCfg(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkConfig_t *pstSclClkCfg);

void MI_SCL_DRVCFG_ClkSetEnable(MI_SCL_IMPL_ClkType_e eClkType, MI_BOOL bEn);

void MI_SCL_DRVCFG_PlatformInit(void);

void MI_SCL_DRVCFG_PlatformDeInit(void);

void MI_SCL_DRVCFG_SetHwAutoSyncLdcCfg(MI_BOOL bEn);

MI_S32 MI_SCL_DRVCFG_SetTrigger(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_SCL_DRVCFG_GetPtsInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_PtsType_e ePtsType);

MI_U32 MI_SCL_DRVCFG_GetDvFifoFence(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_U16 *pu16DvFence);

void MI_SCL_DRVCFG_ReadHvspFilterTblByPath(MI_U32 u32HvspId, MI_BOOL bUp, MI_U8 *pu8HsptablePath, MI_U8 *pu8VsptablePath, MI_U8 u8TableId);

MI_S32 MI_SCL_DRVCFG_RemoveHvspFilterTbl(void);

void MI_SCL_DRVCFG_ClearDvFifo(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_U8 MI_SCL_DRVCFG_GetClkDescript(MI_SCL_IMPL_ClkType_e eClkType, MI_SCL_IMPL_ClkDescript_t **ppstSclClkDescript);

MI_S32 MI_SCL_DRVCFG_GetCMDQ(MI_SCL_DEV SubDevId, MI_BOOL bUseCmdq, MI_U32 u32CmdqBufSize, MI_S32 *ps32CmdqId, MHAL_CMDQ_CmdqInterface_t **pstCmdqInfo);

MI_BOOL MI_SCL_DRVCFG_GopDoctorCfg(MI_SCL_IMPL_GopDoctorCfg_t *pstGopDoctorCfg);

MI_BOOL MI_SCL_DRVCFG_MapConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_BOOL MI_SCL_DRVCFG_PatgenConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, const MHalSclPatgenConfig_t *pPtgenCfg);

MI_S32 MI_SCL_DRVCFG_PtsEnable(MI_SCL_IMPL_ChnRes_t *pstChnRes, const MI_BOOL bEnable);

MI_S32 MI_SCL_DRVCFG_ReleaseCMDQ(MI_S32 s32CmdqId);

MI_BOOL MI_SCL_DRVCFG_Reset(void *pvCtx);

void MI_SCL_DRVCFG_SplitString(MI_U8 *pStr, MI_SCL_IMPL_StringCfg_t *pstStrCfg, MI_U32 u32SafeSize);

void MI_SCL_DRVCFG_TsemDown(void);

void MI_SCL_DRVCFG_TsemUp(void);

MI_S32 MI_SCL_DRVCFG_UpdateAndKickOffPriCmdq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_U16 u16TaskFence);

#endif
