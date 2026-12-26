#ifndef _IMPL_SYS_HAL_COMMON_HAL_CMDQ_INTERNAL_H_
#define _IMPL_SYS_HAL_COMMON_HAL_CMDQ_INTERNAL_H_

#include "../../common/hal_common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"

struct HAL_CMDQ_internal_apis_s
{
    MHAL_CMDQ_EarlyRunStatus_e (*mhal_cmdq_GetEarlyRunStatus)(MS_S32);
    MS_S32 (*mhal_cmdq_DirectModeEarlyRun)(MS_S32, MHAL_CMDQ_Mmap_Info_t *);
    MS_S32 (*mhal_cmdq_DirectModeEarlyRunStop)(MS_S32);
    MS_S32 (*mhal_cmdq_DirectModeByteModeCmd)(MS_S32, MHAL_CMDQ_ByteSel_e, void *);
    MS_U32 (*mhal_cmdq_GetCmdqHWNumber)(void);
    MS_S32 (*mhal_cmdq_GetBridgeFreeId)(MHAL_CMDQ_BridgeIP_e);
    MS_S32 (*mhal_cmdq_GetFreeId)(void);
    MS_S32 (*mhal_cmdq_GetSpecificId)(MS_S32);
    void (*mhal_cmdq_ReleaseId)(MS_S32);
    MS_S32 (*mhal_cmdq_InitCmdqMmapInfo)(MHAL_CMDQ_Mmap_Info_t *);
    MS_S32 (*mhal_cmdq_DeinitCmdqMmapInfo)(void);
    MHAL_CMDQ_CmdqInterface_t *(*mhal_cmdq_GetSysCmdqService)(MS_S32, MHAL_CMDQ_BufDescript_t *, MS_BOOL);
    MHAL_CMDQ_CmdqInterface_t *(*mhal_cmdq_CreateMemoryScriptCmdq)(MHAL_CMDQ_BufDescript_t *);
    MS_S32 (*mhal_cmdq_DestoryMemoryScriptCmdq)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*mhal_cmdq_GetMemCmdqBufAddr)(MHAL_CMDQ_CmdqInterface_t *, ss_miu_addr_t *);
    MHAL_CMDQ_CmdqInterface_t *(*mhal_cmdq_GetSysCmdqServiceBufferDirectMode)(MS_S32, MS_BOOL);
    void (*mhal_cmdq_ReleaseSysCmdqService)(MS_S32);
    void (*mhal_cmdq_ReleaseSysCmdqServiceBufferDirectMode)(MS_S32);
    MS_S32 (*mhal_cmdq_HostControlSlave)(MHAL_CMDQ_CmdqInterface_t *, void *, ss_miu_addr_t, MS_U32, MS_S32);
    MS_S32 (*mhal_cmdq_HostAddWaitSlaveIdle)(MHAL_CMDQ_CmdqInterface_t *, MS_S32);
    MS_S32 (*mhal_cmdq_EnableRunCmdInt)(MHAL_CMDQ_CmdqInterface_t *, MS_BOOL);
    MS_S32 (*mhal_cmdq_WriteRegCmdqMaskWithInt)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16, MHAL_CMDQ_RunCmdIntSel_e);
    MS_S32 (*mhal_cmdq_SetImiMode)(MS_S32, MS_BOOL);
    MS_S32 (*mhal_cmdq_Suspend)(void);
    MS_S32 (*mhal_cmdq_Resume)(void);
    s32 (*mhal_cmdq_SetTimeoutByPriv)(void *, u32);
    void (*mhal_cmdq_AnalysisCrashCommand)(void *, u32, u32, u32, u32, u8);
    u32 (*hal_cmdq_ReadPointer)(u32);
    u32 (*Hal_cmdq_BuffReadPointer)(u32);
    u32 (*Hal_cmdq_ErrorCommand)(u32, u32);
    void (*hal_cmdq_SetIsrMsk)(u32, u32);
    u16 (*hal_cmdq_GetIsrMsk)(u32);
    MS_S32 (*mhal_cmdq_SetPtsFrameIdx)(MHAL_CMDQ_CmdqInterface_t *, MS_U8);
    u32 (*hal_cmdq_GetPtsCounterVal)(u32);
    s32 (*hal_cmdq_GetPtsFifoItem)(u32, u32 *, u8 *);
    s32 (*hal_cmdq_PopPtsFifoItem)(u32);
    void (*drv_cmdq_LockBuf)(MS_BOOL);
};

typedef struct HAL_CMDQ_internal_apis_s HAL_CMDQ_internal_apis_t;

extern HAL_CMDQ_internal_apis_t g_cmdq_internal_apis;

HAL_CMDQ_internal_apis_t *HAL_CMDQ_GetInternalApis(void);

MHAL_CMDQ_EarlyRunStatus_e MHal_cmdq_GetEarlyRunStatus(MS_S32 nCmdqId);

MS_S32 MHal_cmdq_DirectModeEarlyRun(MS_S32 nCmdqId, MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);

MS_S32 MHal_cmdq_DirectModeEarlyRunStop(MS_S32 nCmdqId);

MS_S32 MHal_cmdq_DirectModeByteModeCmd(MS_S32 nCmdqId, MHAL_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf);

MS_U32 MHal_cmdq_GetCmdqHWNumber(void);

MS_S32 MHal_cmdq_GetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp);

MS_S32 MHal_cmdq_GetFreeId(void);

MS_S32 MHal_cmdq_GetSpecificId(MS_S32 nCmdqId);

void MHal_cmdq_ReleaseId(MS_S32 nCmdqId);

MS_S32 MHal_cmdq_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);

MS_S32 MHal_cmdq_DeinitCmdqMmapInfo(void);

MHAL_CMDQ_CmdqInterface_t *MHal_cmdq_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp, MS_BOOL bForceRIU);

MHAL_CMDQ_CmdqInterface_t *MHal_cmdq_CreateMemoryScriptCmdq(MHAL_CMDQ_BufDescript_t *pCmdqBufDesp);

MS_S32 MHal_cmdq_DestoryMemoryScriptCmdq(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf);

MS_S32 MHal_cmdq_GetMemCmdqBufAddr(MHAL_CMDQ_CmdqInterface_t *pCmdqMemScriptInf, ss_miu_addr_t *pStartAddr);

MHAL_CMDQ_CmdqInterface_t *MHal_cmdq_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU);

void MHal_cmdq_ReleaseSysCmdqService(MS_S32 nCmdqId);

void MHal_cmdq_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId);

MS_S32 MHal_cmdq_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, void *pBufVir, ss_miu_addr_t nBufMiu, MS_U32 u32CmdNum, MS_S32 nSlaveCmdqId);

MS_S32 MHal_cmdq_HostAddWaitSlaveIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_S32 nSlaveCmdqId);

MS_S32 MHal_cmdq_EnableRunCmdInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_BOOL bEnable);

MS_S32 MHal_cmdq_WriteRegCmdqMaskWithInt(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32RegAddr, MS_U16 u16Value, MS_U16 u16WriteMask, MHAL_CMDQ_RunCmdIntSel_e eIntSel);

MS_S32 MHal_cmdq_SetImiMode(MS_S32 nCmdqId, MS_BOOL bEnable);

MS_S32 MHal_cmdq_Suspend(void);

MS_S32 MHal_cmdq_Resume(void);

s32 MHal_cmdq_SetTimeoutByPriv(void *pPriv, u32 nTimeNs);

void MHal_cmdq_AnalysisCrashCommand(void *pPriv, u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit, u32 command_15_0_bit, u8 dump_mode);

MS_S32 MHal_cmdq_SetPtsFrameIdx(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U8 u8FrameIdx);

#endif
