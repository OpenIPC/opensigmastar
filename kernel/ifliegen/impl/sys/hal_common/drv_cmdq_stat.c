#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "hal_cmdq_reg.h"
#include "mhal_cmdq.h"
#include "hal_cmdq_misc.h"
#include "drv_cmdq_stat.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_chunk.h"
#include "mi_sys_modparam.h"
#include "mi_sys_cmdq.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_proc.h"
#include "mi_sys_mprotect.h"
#include "mi_sys_common_param.h"
#include "sys_macros.h"

DRV_CMDQ_STAT_DbgParam_t g_tCmdqDbgParam;

u32 DRV_CMDQ_STAT_Init(void)
{
    u32 i;

    CamOsMemset(g_tCmdqDbgParam.astDrvCmdqStatInfo, 0, sizeof(g_tCmdqDbgParam.astDrvCmdqStatInfo));
    for (i = 0; i < DRVCMDQ_IP_MAX; i++)
    {
        g_tCmdqDbgParam.astDrvCmdqStatInfo[i].stKickHist.nMaxHistCount = DRVCMDQSTAT_HIST_MAX;
    }
    g_stMiSysModRefDbgParam.pstCmdqDbgParam = &g_tCmdqDbgParam;
    return 0;
}

u32 DRV_CMDQ_STAT_Clear(u32 u32CmdId)
{
    CamOsMemset(&g_tCmdqDbgParam.astDrvCmdqStatInfo[u32CmdId].stKickHist, 0, sizeof(DRV_CMDQ_STAT_KickHist_t));
    CamOsMemset(&g_tCmdqDbgParam.astDrvCmdqStatInfo[u32CmdId].stCmdCount, 0, sizeof(DRV_CMDQ_STAT_Cmd_t));
    g_tCmdqDbgParam.astDrvCmdqStatInfo[u32CmdId].stKickHist.nMaxHistCount = DRVCMDQSTAT_HIST_MAX;
    return 0;
}

u32 DRV_CMDQ_STAT_KickInfoPut(u32 u32CmdId, ss_miu_addr_t PointWrite, u32 LastFireCount)
{
#define KICK_HIST g_tCmdqDbgParam.astDrvCmdqStatInfo[u32CmdId].stKickHist
    KICK_HIST.aphyBufLastFireWrite[KICK_HIST.nCurrIdx] = PointWrite;
    KICK_HIST.au32BufLastFireCount[KICK_HIST.nCurrIdx] = LastFireCount;
    CamOsGetMonotonicTime(&KICK_HIST.stTimeStampFire[KICK_HIST.nCurrIdx]);
    if (++KICK_HIST.nCurrIdx == DRVCMDQSTAT_HIST_MAX)
    {
        KICK_HIST.nCurrIdx = 0;
    }
#undef KICK_HIST
    return 0;
}

u32 DRV_CMDQ_STAT_CmdCountIncrease(u32 u32CmdId, DRV_CMDQ_STAT_CmdType_e eCmdType, u32 count)
{
    g_tCmdqDbgParam.astDrvCmdqStatInfo[u32CmdId].stCmdCount.nCmdCount[eCmdType] += count;
    return 0;
}
