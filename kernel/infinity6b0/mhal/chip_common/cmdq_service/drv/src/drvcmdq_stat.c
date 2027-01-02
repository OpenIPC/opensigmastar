#include "cam_os_wrapper.h"
#include "../inc/drv_cmdq.h"
#include "../inc/drvcmdq_stat.h"

unsigned int DrvCmdqStatInit(void);
unsigned int DrvCmdqStatClear(DrvCcmdqId_e eCmdId);
unsigned int DrvCmdqStatKickInfoPut(DrvCcmdqId_e eCmdId, unsigned int PointWrite, unsigned int LastFireCount);
unsigned int DrvCmdqStatCmdCountIncrease(DrvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, unsigned int count);

DrvCmdqStatInfo_t gDrvCmdqStatInfo[4];

char gDrvCmdqCmdStr[6][10] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ", "INVALID"};

unsigned int DrvCmdqStatInit(void)
{
    u32 i;

    memset(gDrvCmdqStatInfo, 0, sizeof(gDrvCmdqStatInfo));
    for (i = 0; i < 4; i++)
    {
        gDrvCmdqStatInfo[i].stKickHist.nMaxHistCount = 10;
    }
    return 0;
}

unsigned int DrvCmdqStatClear(DrvCcmdqId_e eCmdId)
{
    memset(&gDrvCmdqStatInfo[eCmdId].stKickHist, 0, sizeof(DrvCmdqStatKickHist_t));
    memset(&gDrvCmdqStatInfo[eCmdId].stCmdCount, 0, sizeof(DrvCmdqStatCmd_t));
    gDrvCmdqStatInfo[eCmdId].stKickHist.nMaxHistCount = 10;
    return 0;
}

unsigned int DrvCmdqStatKickInfoPut(DrvCcmdqId_e eCmdId, unsigned int PointWrite, unsigned int LastFireCount)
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

unsigned int DrvCmdqStatCmdCountIncrease(DrvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, unsigned int count)
{
    gDrvCmdqStatInfo[eCmdId].stCmdCount.nCmdCount[eCmdType] += count;
    return 0;
}
