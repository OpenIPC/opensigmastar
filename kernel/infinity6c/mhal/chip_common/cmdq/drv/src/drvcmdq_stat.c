#include "cam_os_wrapper.h"
#include "../inc/drv_cmdq.h"
#include "../inc/drvcmdq_stat.h"

#define DRVCMDQSTAT_IP_MAX   12
#define DRVCMDQSTAT_HIST_MAX 10

DrvCmdqStatInfo_t g_drvCmdqStatInfo[DRVCMDQSTAT_IP_MAX];
char g_drvCmdqCmdStr[E_DRVCMDQSTAT_CMDTYPE_MAX][10] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ", "INVALID"};

u32 DrvCmdqStatInit(void)
{
    u32 i;

    memset(g_drvCmdqStatInfo, 0, sizeof(g_drvCmdqStatInfo));
    for (i = 0; i < DRVCMDQSTAT_IP_MAX; i++)
    {
        g_drvCmdqStatInfo[i].stKickHist.nMaxHistCount = DRVCMDQSTAT_HIST_MAX;
    }
    return 0;
}

u32 DrvCmdqStatClear(drvCcmdqId_e eCmdId)
{
    memset(&g_drvCmdqStatInfo[eCmdId].stKickHist, 0, sizeof(DrvCmdqStatKickHist_t));
    memset(&g_drvCmdqStatInfo[eCmdId].stCmdCount, 0, sizeof(DrvCmdqStatCmd_t));
    g_drvCmdqStatInfo[eCmdId].stKickHist.nMaxHistCount = DRVCMDQSTAT_HIST_MAX;
    return 0;
}

u32 DrvCmdqStatKickInfoPut(drvCcmdqId_e eCmdId, ss_miu_addr_t PointWrite, u32 LastFireCount)
{
    DrvCmdqStatKickHist_t *pstKickHist = &g_drvCmdqStatInfo[eCmdId].stKickHist;

    pstKickHist->BufLastFireWrite[pstKickHist->nCurrIdx] = PointWrite;
    pstKickHist->BufLastFireCount[pstKickHist->nCurrIdx] = LastFireCount;
    CamOsGetMonotonicTime(&pstKickHist->stTimeStampFire[pstKickHist->nCurrIdx]);
    if (pstKickHist->nCurrIdx == DRVCMDQSTAT_HIST_MAX - 1)
    {
        pstKickHist->nCurrIdx = 0;
    }
    else
    {
        pstKickHist->nCurrIdx++;
    }
    return 0;
}

u32 DrvCmdqStatCmdCountIncrease(drvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, u32 count)
{
    g_drvCmdqStatInfo[eCmdId].stCmdCount.nCmdCount[eCmdType] += count;
    return 0;
}
