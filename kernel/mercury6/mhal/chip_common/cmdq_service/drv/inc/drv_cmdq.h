#ifndef _CHIP_COMMON_CMDQ_SERVICE_DRV_INC_DRV_CMDQ_H_
#define _CHIP_COMMON_CMDQ_SERVICE_DRV_INC_DRV_CMDQ_H_

#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef enum
{
    DRV_CMDQ_INTATR_SINGLE = 0,
    DRV_CMDQ_INTATR_SEPERATE = 1,
    DRV_CMDQ_INTATR_MAX = 2,
} DRV_CMDQ_INT_ATR_e;

typedef u32 DrvCmdqIPSupport_e;

typedef u32 DrvCcmdqId_e;

typedef enum
{
    DRVCMDQ_BYTE_SEL_ALL = 0,
    DRVCMDQ_BYTE_SEL_HBYTE = 1,
    DRVCMDQ_BYTE_SEL_LBYTE = 2,
} DRV_CMDQ_ByteSel;

struct _CmdqPollTimeRegInfo_t
{
    u32 nCmdqCtlReg;
    u32 nDummyReg;
    u32 nInitDone;
};

typedef struct _CmdqPollTimeRegInfo_t CmdqPollTimeRegInfo_t;

struct _CmdqBufferInfor_s
{
    u32 BufPhy;
    u32 BufVir;
    u32 nBufSize;
};

typedef struct _CmdqBufferInfor_s CmdqBufferInfor_t;

struct _CmdqQueInfor_s
{
    u8 *pBufStart;
    u8 *pBufEnd;
    u8 *pBufWrite;
    u8 *pBufReadHw;
    u8 *pBufFireWriteHw;
    u8 *pBufLastFireWriteHw;
    u32 nCurCmdCount;
    u32 nTotalCmdCount;
};

typedef struct _CmdqQueInfor_s CmdqQueInfor_t;

struct _CmdqInterfacePriv_s
{
    u8 bUsed;
    u8 bFirstFireDone;
    DrvCcmdqId_e CmdqIpId;
    DrvCmdqIPSupport_e nCmdqDrvIpId;
    bool bForceRIU;
    u32 nCmdMode;
    u32 nCmdMiuSel;
    u32 nCmdqRiuBase;
    u32 nCmdqIrq;
    bool nCmdqIsIrqReq;
    CamOsMutex_t tCmdqMutex;
    CmdqBufferInfor_t tCmdqBuf;
    CmdqQueInfor_t tCmdqInfo;
    u16 nForbiddenTag[128];
    CamOsTsem_t tIrqWaitSem;
    void (*pCmdqIsrCallBack)(u32);
};

typedef struct _CmdqInterfacePriv_s CmdqInterfacePriv_t;

typedef unsigned int DRVCMDQ_RESULT;

CmdqInterfacePriv_t *MDrvCmdqInit(DrvCcmdqId_e eCmdId, int nMode);

void MDrvCmdqSetBufInfo(CmdqInterfacePriv_t *pPrivData);

CmdqInterfacePriv_t *MDrvGetCmdqPrivateDataByCmdqId(DrvCcmdqId_e eCmdId);

s32 MdrvCmdqGetFreeId(s32 nCmdqId);

void MdrvCmdqReleaseId(s32 nCmdqId);

DRV_CMDQ_INT_ATR_e MdrvCmdq_GetIntAtr(void);

void MDrvRelesaeCmdqService(CmdqInterfacePriv_t *pPrivData);

u32 MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum);

s32 MDrvCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask);

u32 MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size);

s32 MDrvCmdqWriteCommand(void *pPriv, u32 reg_addr, u16 value);

u32 MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, u16 u16Size);

s32 MDrvCmdqPollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq);

s32 MDrvCmdqWaitCommand(void *pPriv, u8 nTrigEvnt);

s32 MDrvCmdqKickOfftCommand(void *pPriv);

s32 MDrvCmdqKickOfftCommandByTag(void *pPriv, u16 nTagValue);

bool MDrvCmdqIsIdle(void *pPriv);

s32 MDrvAbortCmdqCommand(void *pPriv);

s32 MDrvCmdqWriteDummyRegister(void *pPriv, u16 nValue);

u16 MDrvCmdqReadDummyRegister(void *pPriv);

void MDrvCmdqAnalysisCrashCommand(u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit, u32 command_15_0_bit, bool dump_mode);

u16 MDrvCmdqReadIrqStatus(void *pPriv);

s32 MDrvCmdqResetEngine(void *pPriv);

s32 MDrvCmdqClearTriggerEvent(void *pPriv, u16 u16Event);

s32 MDrvCmdqCmdDelay(void *pPriv, u32 nTimens);

u32 MDrvCmdqGetCurrentCmdqNumber(void *pPriv);

s32 MDrvCmdqPollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq, u32 nTimeNs);

int MDrvCmdqGetHWNum(void);

u32 MDrvCmdqGetAppEventDummyRegAddr(void *pPriv);

u16 MDrvCmdqEarlyRunIsIdle(DrvCcmdqId_e eCmdId);

s32 MDrvCmdqDirectModeEarlyRun(DrvCcmdqId_e eCmdId, u32 u32CmdqBufPhyAddr, u32 u32CmdqBufSize);

s32 MDrvCmdqDirectModeEarlyRunStop(DrvCcmdqId_e eCmdId);

s32 MDrvCmdqAddByteModeCmd(DrvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel eByteSel, void *pCmdqBuf);

s32 MDrvCmdqHostControlSlave(void *pPriv, u32 buf_vir, u32 buf_phy, u32 cmd_num, s32 slave_id);

s32 MDrvCmdqHostAddWaitSlaveIdle(void *pPriv, s32 slave_id);

void MDrvCmdqSetWeight(void *pPriv, u32 nWeight);

#endif
