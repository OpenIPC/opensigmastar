#ifndef _DRV_CMDQ_STAT_H_
#define _DRV_CMDQ_STAT_H_

typedef struct DRV_CMDQ_STAT_Cmd_s DRV_CMDQ_STAT_Cmd_t;
typedef struct DRV_CMDQ_STAT_DbgParam_s DRV_CMDQ_STAT_DbgParam_t;
typedef struct DRV_CMDQ_STAT_Info_s DRV_CMDQ_STAT_Info_t;
typedef struct DRV_CMDQ_STAT_KickHist_s DRV_CMDQ_STAT_KickHist_t;
typedef struct HAL_CMDQ_MISC_InterfacePriv_s HAL_CMDQ_MISC_InterfacePriv_t;

#include "cam_os_wrapper.h"
#include "hal_cmdq_misc.h"
#include "hal_cmdq_reg.h"

struct DRV_CMDQ_STAT_KickHist_s
{
    ss_miu_addr_t aphyBufLastFireWrite[10];
    u32 au32BufLastFireCount[10];
    CamOsTimespec_t stTimeStampFire[10];
    u32 nMaxHistCount;
    u32 nCurrIdx;
};

typedef struct DRV_CMDQ_STAT_KickHist_s DRV_CMDQ_STAT_KickHist_t;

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
} DRV_CMDQ_STAT_CmdType_e;

struct DRV_CMDQ_STAT_Cmd_s
{
    u32 nCmdCount[8];
};

typedef struct DRV_CMDQ_STAT_Cmd_s DRV_CMDQ_STAT_Cmd_t;

struct DRV_CMDQ_STAT_Info_s
{
    DRV_CMDQ_STAT_KickHist_t stKickHist;
    DRV_CMDQ_STAT_Cmd_t stCmdCount;
};

typedef struct DRV_CMDQ_STAT_Info_s DRV_CMDQ_STAT_Info_t;

struct DRV_CMDQ_STAT_DbgParam_s
{
    DRV_CMDQ_STAT_Info_t astDrvCmdqStatInfo[8];
    HAL_CMDQ_MISC_InterfacePriv_t astDrvCmdPriv[8];
    RegCmdqCtrl_t *pastCmdqCtrl[8];
    u32 au32PeakCmdNum[8];
    u32 u32CmdqDbgLvl;
    u32 u32McuClk;
};

typedef struct DRV_CMDQ_STAT_DbgParam_s DRV_CMDQ_STAT_DbgParam_t;

extern DRV_CMDQ_STAT_DbgParam_t g_tCmdqDbgParam;

u32 DRV_CMDQ_STAT_Init(void);

u32 DRV_CMDQ_STAT_Clear(u32 u32CmdId);

u32 DRV_CMDQ_STAT_KickInfoPut(u32 u32CmdId, ss_miu_addr_t PointWrite, u32 LastFireCount);

u32 DRV_CMDQ_STAT_CmdCountIncrease(u32 u32CmdId, DRV_CMDQ_STAT_CmdType_e eCmdType, u32 count);

#endif
