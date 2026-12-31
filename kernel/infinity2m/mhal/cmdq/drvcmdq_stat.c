#include "cam_os_wrapper.h"
#include "drv_cmdq.h"
#include "drvcmdq_stat.h"

u32 DrvCmdqStatInit(void);
u32 DrvCmdqStatClear(DrvCcmdqId_e eCmdId);
u32 DrvCmdqStatKickInfoPut(DrvCcmdqId_e eCmdId, u32 PointWrite, u32 LastFireCount);
u32 DrvCmdqStatCmdCountIncrease(DrvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, u32 count);

DrvCmdqStatInfo_t gDrvCmdqStatInfo[CMDQ_NUMBER_MAX];

char gDrvCmdqCmdStr[6][10] = {"NULL", "WRITE", "WAIT", "POLLEQ", "POLLNEQ", "INVALID"};

u32 DrvCmdqStatInit(void)
{
    u32 i;

    memset(gDrvCmdqStatInfo, 0, sizeof(gDrvCmdqStatInfo));
    for (i = 0; i < CMDQ_NUMBER_MAX; i++)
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
    gDrvCmdqStatInfo[eCmdId].stKickHist.BufLastFireWrite[gDrvCmdqStatInfo[eCmdId].stKickHist.nCurrIdx] = PointWrite;
    gDrvCmdqStatInfo[eCmdId].stKickHist.BufLastFireCount[gDrvCmdqStatInfo[eCmdId].stKickHist.nCurrIdx] = LastFireCount;
    CamOsGetMonotonicTime(&gDrvCmdqStatInfo[eCmdId].stKickHist.stTimeStampFire[gDrvCmdqStatInfo[eCmdId].stKickHist.nCurrIdx]);
    gDrvCmdqStatInfo[eCmdId].stKickHist.nCurrIdx++;
    if (gDrvCmdqStatInfo[eCmdId].stKickHist.nCurrIdx == 10)
        gDrvCmdqStatInfo[eCmdId].stKickHist.nCurrIdx = 0;
    return 0;
}

u32 DrvCmdqStatCmdCountIncrease(DrvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, u32 count)
{
    gDrvCmdqStatInfo[eCmdId].stCmdCount.nCmdCount[eCmdType] += count;
    return 0;
}
