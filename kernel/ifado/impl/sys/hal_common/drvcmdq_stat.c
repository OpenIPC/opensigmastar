#include <linux/mutex.h>
#include "cam_os_wrapper.h"
#include "../../common/hal_common/mhal_common.h"
#include "hal_cmdq_reg.h"
#include "mhal_cmdq.h"
#include "hal_cmdq_misc.h"
#include "drvcmdq_stat.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "../mi_sys_inferGraph.h"
#include "../mi_sys_buf_mgr.h"
#include "../../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "../mi_sys_chunk.h"
#include "../mi_sys_modparam.h"
#include "../mi_sys_cmdq.h"
#include "../mi_sys_frc.h"
#include "../../../interface/include/sys/mi_sys_impl.h"
#include "../mi_sys_proc.h"
#include "../mi_sys_mprotect.h"
#include "../mi_sys_common_param.h"

DrvCmdqDbgParam_t g_tCmdqDbgParam;

static DEFINE_MUTEX(g_stCmdqBufLock);

void DrvCmdqLockBuf(MS_BOOL bLock)
{
    if (bLock)
    {
        mutex_lock(&g_stCmdqBufLock);
    }
    else
    {
        mutex_unlock(&g_stCmdqBufLock);
    }
}

u32 DrvCmdqStatInit(void)
{
    int i;

    CamOsMemset(g_tCmdqDbgParam.g_drvCmdqStatInfo, 0, sizeof(g_tCmdqDbgParam.g_drvCmdqStatInfo));
    for (i = 0; i < DRVCMDQ_IP_MAX; i++)
    {
        g_tCmdqDbgParam.g_drvCmdqStatInfo[i].stKickHist.nMaxHistCount = DRVCMDQSTAT_HIST_MAX;
    }
    g_stMiSysModRefDbgParam.pstCmdqDbgParam = &g_tCmdqDbgParam;
    return 0;
}

u32 DrvCmdqStatClear(u32 u32CmdId)
{
    CamOsMemset(&g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist, 0, sizeof(DrvCmdqStatKickHist_t));
    CamOsMemset(&g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stCmdCount, 0, sizeof(DrvCmdqStatCmd_t));
    g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.nMaxHistCount = DRVCMDQSTAT_HIST_MAX;
    return 0;
}

u32 DrvCmdqStatKickInfoPut(u32 u32CmdId, ss_miu_addr_t PointWrite, u32 LastFireCount)
{
    g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.BufLastFireWrite[g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.nCurrIdx] = PointWrite;
    g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.BufLastFireCount[g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.nCurrIdx] = LastFireCount;
    CamOsGetMonotonicTime(&g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.stTimeStampFire[g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.nCurrIdx]);
    if (g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.nCurrIdx == DRVCMDQSTAT_HIST_MAX - 1)
    {
        g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.nCurrIdx = 0;
    }
    else
    {
        g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stKickHist.nCurrIdx++;
    }
    return 0;
}

u32 DrvCmdqStatCmdCountIncrease(u32 u32CmdId, DrvCmdqStatCmdType_e eCmdType, u32 count)
{
    g_tCmdqDbgParam.g_drvCmdqStatInfo[u32CmdId].stCmdCount.nCmdCount[eCmdType] += count;
    return 0;
}
