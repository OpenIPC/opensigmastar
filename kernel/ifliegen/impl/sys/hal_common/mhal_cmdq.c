#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq.h"
#include "hal_cmdq_misc.h"
#include "drv_cmdq.h"
#include "drv_cmdq_stat.h"

MHAL_CMDQ_Apis_t g_cmdqInternalApis = {
    .mhal_cmdq_GetEarlyRunStatus = DRV_CMDQ_GetEarlyRunStatus,
    .mhal_cmdq_DirectModeEarlyRun = DRV_CMDQ_DirectModeEarlyRun,
    .mhal_cmdq_DirectModeEarlyRunStop = DRV_CMDQ_DirectModeEarlyRunStop,
    .mhal_cmdq_GetCmdqHwNumber = DRV_CMDQ_GetCmdqHWNumber,
    .mhal_cmdq_GetBridgeFreeId = DRV_CMDQ_GetBridgeFreeId,
    .mhal_cmdq_GetFreeId = DRV_CMDQ_GetFreeId,
    .mhal_cmdq_GetSpecificId = DRV_CMDQ_GetSpecificId,
    .mhal_cmdq_ReleaseId = DRV_CMDQ_ReleaseId,
    .mhal_cmdq_InitCmdqMmapInfo = DRV_CMDQ_InitCmdqMmapInfo,
    .mhal_cmdq_DeinitCmdqMmapInfo = DRV_CMDQ_DeinitCmdqMmapInfo,
    .mhal_cmdq_GetSysCmdqService = DRV_CMDQ_GetSysCmdqService,
    .mhal_cmdq_CreateMemoryScriptCmdq = DRV_CMDQ_CreateMemoryScriptCmdq,
    .mhal_cmdq_DestoryMemoryScriptCmdq = DRV_CMDQ_DestoryMemoryScriptCmdq,
    .mhal_cmdq_GetMemCmdqBufAddr = DRV_CMDQ_GetMemCmdqBufAddr,
    .mhal_cmdq_GetSysCmdqServiceBufferDirectMode = DRV_CMDQ_GetSysCmdqServiceBufferDirectMode,
    .mhal_cmdq_ReleaseSysCmdqService = DRV_CMDQ_ReleaseSysCmdqService,
    .mhal_cmdq_ReleaseSysCmdqServiceBufferDirectMode = DRV_CMDQ_ReleaseSysCmdqServiceBufferDirectMode,
    .mhal_cmdq_HostControlSlave = DRV_CMDQ_HostControlSlave,
    .mhal_cmdq_HostAddWaitSlaveIdle = DRV_CMDQ_HostAddWaitSlaveIdle,
    .mhal_cmdq_EnableRunCmdInt = DRV_CMDQ_EnableRunCmdInt,
    .mhal_cmdq_WriteRegCmdqMaskWithInt = DRV_CMDQ_WriteRegCmdqMaskWithInt,
    .mhal_cmdq_SetImiMode = DRV_CMDQ_SetImiMode,
    .mhal_cmdq_Suspend = DRV_CMDQ_Suspend,
    .mhal_cmdq_Resume = DRV_CMDQ_Resume,
    .mhal_cmdq_SetTimeoutByPriv = DRV_CMDQ_SetTimeoutByPriv,
    .mhal_cmdq_AnalysisCrashCommand = DRV_CMDQ_AnalysisCrashCommand,
    .hal_cmdq_ReadPointer = HAL_CMDQ_ReadPointer,
    .hal_cmdq_BuffReadPointer = HAL_CMDQ_BuffReadPointer,
    .hal_cmdq_ErrorCommand = HAL_CMDQ_ErrorCommand,
    .hal_cmdq_SetIsrMsk = HAL_CMDQ_SetIsrMsk,
    .hal_cmdq_GetIsrMsk = HAL_CMDQ_GetIsrMsk,
    .mhal_cmdq_SetPtsFrameIdx = DRV_CMDQ_SetPtsFrameIdx,
    .hal_cmdq_GetPtsCounterVal = HAL_CMDQ_GetPtsCounterVal,
    .hal_cmdq_GetPtsFifoItem = HAL_CMDQ_GetPtsFifoItem,
    .hal_cmdq_PopPtsFifoItem = HAL_CMDQ_PopPtsFifoItem,
    .drv_cmdq_LockBuf = DRV_CMDQ_LockBuf,
};

MHAL_CMDQ_Apis_t *MHAL_CMDQ_GetApis(void)
{
    return &g_cmdqInternalApis;
}
