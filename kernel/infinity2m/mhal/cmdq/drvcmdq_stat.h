#ifndef _MHAL_CHIP_COMMON_CMDQ_SERVICE_DRV_INC_DRVCMDQ_STAT_H_
#define _MHAL_CHIP_COMMON_CMDQ_SERVICE_DRV_INC_DRVCMDQ_STAT_H_

#include "cam_os_wrapper.h"
#include "drv_cmdq.h"

struct DrvCmdqStatKickHist_s
{
    u32 BufLastFireWrite[10];
    u32 BufLastFireCount[10];
    CamOsTimespec_t stTimeStampFire[10];
    u32 nMaxHistCount;
    u32 nCurrIdx;
};

typedef struct DrvCmdqStatKickHist_s DrvCmdqStatKickHist_t;

typedef enum
{
    DRVCMDQSTAT_CMDTYPE_NULL = 0,
    DRVCMDQSTAT_CMDTYPE_WRITE = 1,
    DRVCMDQSTAT_CMDTYPE_WAIT = 2,
    DRVCMDQSTAT_CMDTYPE_POLLEQ = 3,
    DRVCMDQSTAT_CMDTYPE_POLLNEQ = 4,
    DRVCMDQSTAT_CMDTYPE_INVALID = 5,
    DRVCMDQSTAT_CMDTYPE_MAX = 6,
} DrvCmdqStatCmdType_e;

struct DrvCmdqStatCmd_s
{
    u32 nCmdCount[6];
};

typedef struct DrvCmdqStatCmd_s DrvCmdqStatCmd_t;

struct DrvCmdqStatInfo_s
{
    DrvCmdqStatKickHist_t stKickHist;
    DrvCmdqStatCmd_t stCmdCount;
};

typedef struct DrvCmdqStatInfo_s DrvCmdqStatInfo_t;

u32 DrvCmdqStatInit(void);

u32 DrvCmdqStatClear(DrvCcmdqId_e eCmdId);

u32 DrvCmdqStatKickInfoPut(DrvCcmdqId_e eCmdId, u32 PointWrite, u32 LastFireCount);

u32 DrvCmdqStatCmdCountIncrease(DrvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, u32 count);

#endif
