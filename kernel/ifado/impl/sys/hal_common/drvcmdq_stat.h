#ifndef _IMPL_SYS_HAL_COMMON_DRVCMDQ_STAT_H_
#define _IMPL_SYS_HAL_COMMON_DRVCMDQ_STAT_H_

#include "cam_os_wrapper.h"
#include "hal_cmdq_misc.h"
#include "hal_cmdq_reg.h"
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
    E_DRVCMDQSTAT_CMDTYPE_X32DATA = 5,
    E_DRVCMDQSTAT_CMDTYPE_X32MASK = 6,
    E_DRVCMDQSTAT_CMDTYPE_INVALID = 7,
    E_DRVCMDQSTAT_CMDTYPE_MAX = 8,
} DrvCmdqStatCmdType_e;

struct DrvCmdqStatCmd_s
{
    u32 nCmdCount[8];
};

typedef struct DrvCmdqStatCmd_s DrvCmdqStatCmd_t;

struct DrvCmdqStatInfo_s
{
    DrvCmdqStatKickHist_t stKickHist;
    DrvCmdqStatCmd_t stCmdCount;
};

typedef struct DrvCmdqStatInfo_s DrvCmdqStatInfo_t;

#define DRVCMDQ_IP_MAX 4
#define DRVCMDQSTAT_HIST_MAX 10

struct CmdqDbgParam_s
{
    DrvCmdqStatInfo_t g_drvCmdqStatInfo[DRVCMDQ_IP_MAX];
    CmdqInterfacePriv_t g_drvCmdPriv[DRVCMDQ_IP_MAX];
    RegCmdqCtrl_t *g_cmdqCtrl[DRVCMDQ_IP_MAX];
    u32 g_u32PeakCmdNum[DRVCMDQ_IP_MAX];
    u32 g_cmdqDbgLvl;
    u32 g_u32McuClk;
};

typedef struct CmdqDbgParam_s DrvCmdqDbgParam_t;

extern DrvCmdqDbgParam_t g_tCmdqDbgParam;

void DrvCmdqLockBuf(MS_BOOL bLock);

u32 DrvCmdqStatInit(void);

u32 DrvCmdqStatClear(u32 u32CmdId);

u32 DrvCmdqStatKickInfoPut(u32 u32CmdId, ss_miu_addr_t PointWrite, u32 LastFireCount);

u32 DrvCmdqStatCmdCountIncrease(u32 u32CmdId, DrvCmdqStatCmdType_e eCmdType, u32 count);

#endif
