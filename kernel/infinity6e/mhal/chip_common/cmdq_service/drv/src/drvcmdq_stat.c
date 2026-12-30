#include "cam_os_wrapper.h"
#include "../inc/drv_cmdq.h"
#include "../inc/drvcmdq_stat.h"

u32 DrvCmdqStatInit(void);
u32 DrvCmdqStatClear(DrvCcmdqId_e eCmdId);
u32 DrvCmdqStatKickInfoPut(DrvCcmdqId_e eCmdId, u32 PointWrite, u32 LastFireCount);
u32 DrvCmdqStatCmdCountIncrease(DrvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, u32 count);

DrvCmdqStatInfo_t gDrvCmdqStatInfo[4];

char gDrvCmdqCmdStr[6][10] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ", "INVALID"};

u32 DrvCmdqStatInit(void)
{
    u32 i;

    memset(gDrvCmdqStatInfo, 0, sizeof(gDrvCmdqStatInfo));
    for (i = 0; i < 4; i++)
    {
        gDrvCmdqStatInfo[i].stKickHist.nMaxHistCount = 10;
    }
    return 0;
}

u32 DrvCmdqStatClear(DrvCcmdqId_e eCmdId)
{
    memset(&gDrvCmdqStatInfo[eCmdId].stKickHist, 0, sizeof(DrvCmdqStatKickHist_t));
    memset(&gDrvCmdqStatInfo[eCmdId].stCmdCount, 0, sizeof(DrvCmdqStatCmd_t));
    gDrvCmdqStatInfo[eCmdId].stKickHist.nMaxHistCount = 10;
    return 0;
}

u32 DrvCmdqStatKickInfoPut(DrvCcmdqId_e eCmdId, u32 PointWrite, u32 LastFireCount)
{
    DrvCmdqStatKickHist_t *pstKickHist = &gDrvCmdqStatInfo[eCmdId].stKickHist;

    pstKickHist->BufLastFireWrite[pstKickHist->nCurrIdx] = PointWrite;
    pstKickHist->BufLastFireCount[pstKickHist->nCurrIdx] = LastFireCount;
    CamOsGetMonotonicTime(&pstKickHist->stTimeStampFire[pstKickHist->nCurrIdx]);
    if (pstKickHist->nCurrIdx == 9)
    {
        pstKickHist->nCurrIdx = 0;
    }
    else
        pstKickHist->nCurrIdx++;
    return 0;
}

u32 DrvCmdqStatCmdCountIncrease(DrvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, u32 count)
{
    gDrvCmdqStatInfo[eCmdId].stCmdCount.nCmdCount[eCmdType] += count;
    return 0;
}
