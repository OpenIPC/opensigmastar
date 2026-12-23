#ifndef _MHAL_CHIP_COMMON_CMDQ_DRV_INC_DRVCMDQ_STAT_H_
#define _MHAL_CHIP_COMMON_CMDQ_DRV_INC_DRVCMDQ_STAT_H_

#include "cam_os_wrapper.h"
#include "drv_cmdq.h"
#include "ms_platform.h"

struct DrvCmdqStatKickHist_s
{
    ss_miu_addr_t BufLastFireWrite[10];
    u32 BufLastFireCount[10];
    CamOsTimespec_t stTimeStampFire[10];
    u32 nMaxHistCount;
    u32 nCurrIdx;
};

typedef struct DrvCmdqStatKickHist_s DrvCmdqStatKickHist_t;

typedef enum
{
    E_DRVCMDQSTAT_CMDTYPE_NULL = 0,
    E_DRVCMDQSTAT_CMDTYPE_WRITE = 1,
    E_DRVCMDQSTAT_CMDTYPE_WAIT = 2,
    E_DRVCMDQSTAT_CMDTYPE_POLLEQ = 3,
    E_DRVCMDQSTAT_CMDTYPE_POLLNEQ = 4,
    E_DRVCMDQSTAT_CMDTYPE_INVALID = 5,
    E_DRVCMDQSTAT_CMDTYPE_MAX = 6,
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

u32 DrvCmdqStatClear(drvCcmdqId_e eCmdId);

u32 DrvCmdqStatKickInfoPut(drvCcmdqId_e eCmdId, ss_miu_addr_t PointWrite, u32 LastFireCount);

u32 DrvCmdqStatCmdCountIncrease(drvCcmdqId_e eCmdId, DrvCmdqStatCmdType_e eCmdType, u32 count);

#endif
