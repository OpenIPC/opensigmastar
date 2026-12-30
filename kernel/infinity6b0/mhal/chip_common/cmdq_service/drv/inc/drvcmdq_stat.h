#ifndef _MHAL_CHIP_COMMON_CMDQ_SERVICE_DRV_INC_DRVCMDQ_STAT_H_
#define _MHAL_CHIP_COMMON_CMDQ_SERVICE_DRV_INC_DRVCMDQ_STAT_H_

#include "cam_os_wrapper.h"
#include "drv_cmdq.h"

struct DrvCmdqStatKickHist_s
{
    unsigned int BufLastFireWrite[10];
    unsigned int BufLastFireCount[10];
    CamOsTimespec_t stTimeStampFire[10];
    unsigned int nMaxHistCount;
    unsigned int nCurrIdx;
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
    unsigned int nCmdCount[6];
};

typedef struct DrvCmdqStatCmd_s DrvCmdqStatCmd_t;

struct DrvCmdqStatInfo_s
{
    DrvCmdqStatKickHist_t stKickHist;
    DrvCmdqStatCmd_t stCmdCount;
};

typedef struct DrvCmdqStatInfo_s DrvCmdqStatInfo_t;

unsigned int DrvCmdqStatInit(void);

unsigned int DrvCmdqStatClear(DrvCcmdqId_e eCmdId);

unsigned int DrvCmdqStatKickInfoPut(DrvCcmdqId_e eCmdId, unsigned int PointWrite, unsigned int LastFireCount);

unsigned int DrvCmdqStatCmdCountIncrease(DrvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, unsigned int count);

#endif
