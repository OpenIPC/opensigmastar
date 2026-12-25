#include "cam_os_wrapper.h"
#include "../../common/hal_common/mhal_common.h"
#include "mhal_cmdq.h"
#include "hal_cmdq.h"
#include "hal_cmdq_internal.h"
#include "drvcmdq_stat.h"

HAL_CMDQ_internal_apis_t g_cmdq_internal_apis = {
    .mhal_cmdq_GetEarlyRunStatus = MHal_cmdq_GetEarlyRunStatus,
    .mhal_cmdq_DirectModeEarlyRun = MHal_cmdq_DirectModeEarlyRun,
    .mhal_cmdq_DirectModeEarlyRunStop = MHal_cmdq_DirectModeEarlyRunStop,
    .mhal_cmdq_DirectModeByteModeCmd = MHal_cmdq_DirectModeByteModeCmd,
    .mhal_cmdq_GetCmdqHWNumber = MHal_cmdq_GetCmdqHWNumber,
    .mhal_cmdq_GetBridgeFreeId = MHal_cmdq_GetBridgeFreeId,
    .mhal_cmdq_GetFreeId = MHal_cmdq_GetFreeId,
    .mhal_cmdq_GetSpecificId = MHal_cmdq_GetSpecificId,
    .mhal_cmdq_ReleaseId = MHal_cmdq_ReleaseId,
    .mhal_cmdq_InitCmdqMmapInfo = MHal_cmdq_InitCmdqMmapInfo,
    .mhal_cmdq_DeinitCmdqMmapInfo = MHal_cmdq_DeinitCmdqMmapInfo,
    .mhal_cmdq_GetSysCmdqService = MHal_cmdq_GetSysCmdqService,
    .mhal_cmdq_CreateMemoryScriptCmdq = MHal_cmdq_CreateMemoryScriptCmdq,
    .mhal_cmdq_DestoryMemoryScriptCmdq = MHal_cmdq_DestoryMemoryScriptCmdq,
    .mhal_cmdq_GetMemCmdqBufAddr = MHal_cmdq_GetMemCmdqBufAddr,
    .mhal_cmdq_GetSysCmdqServiceBufferDirectMode = MHal_cmdq_GetSysCmdqServiceBufferDirectMode,
    .mhal_cmdq_ReleaseSysCmdqService = MHal_cmdq_ReleaseSysCmdqService,
    .mhal_cmdq_ReleaseSysCmdqServiceBufferDirectMode = MHal_cmdq_ReleaseSysCmdqServiceBufferDirectMode,
    .mhal_cmdq_HostControlSlave = MHal_cmdq_HostControlSlave,
    .mhal_cmdq_HostAddWaitSlaveIdle = MHal_cmdq_HostAddWaitSlaveIdle,
    .mhal_cmdq_EnableRunCmdInt = MHal_cmdq_EnableRunCmdInt,
    .mhal_cmdq_WriteRegCmdqMaskWithInt = MHal_cmdq_WriteRegCmdqMaskWithInt,
    .mhal_cmdq_SetImiMode = MHal_cmdq_SetImiMode,
    .mhal_cmdq_Suspend = MHal_cmdq_Suspend,
    .mhal_cmdq_Resume = MHal_cmdq_Resume,
    .mhal_cmdq_SetTimeoutByPriv = MHal_cmdq_SetTimeoutByPriv,
    .mhal_cmdq_AnalysisCrashCommand = MHal_cmdq_AnalysisCrashCommand,
    .hal_cmdq_ReadPointer = Hal_cmdq_ReadPointer,
    .Hal_cmdq_BuffReadPointer = Hal_cmdq_BuffReadPointer,
    .Hal_cmdq_ErrorCommand = Hal_cmdq_ErrorCommand,
    .hal_cmdq_SetIsrMsk = Hal_cmdq_SetIsrMsk,
    .hal_cmdq_GetIsrMsk = Hal_cmdq_GetIsrMsk,
    .mhal_cmdq_SetPtsFrameIdx = MHal_cmdq_SetPtsFrameIdx,
    .hal_cmdq_GetPtsCounterVal = Hal_cmdq_GetPtsCounterVal,
    .hal_cmdq_GetPtsFifoItem = Hal_cmdq_GetPtsFifoItem,
    .hal_cmdq_PopPtsFifoItem = Hal_cmdq_PopPtsFifoItem,
    .drv_cmdq_LockBuf = DrvCmdqLockBuf,
};

HAL_CMDQ_internal_apis_t *HAL_CMDQ_GetInternalApis(void)
{
    return &g_cmdq_internal_apis;
}
