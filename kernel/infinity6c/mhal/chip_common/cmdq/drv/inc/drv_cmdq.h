#ifndef _MHAL_CHIP_COMMON_CMDQ_DRV_INC_DRV_CMDQ_H_
#define _MHAL_CHIP_COMMON_CMDQ_DRV_INC_DRV_CMDQ_H_

#include "../../../../include/common/mhal_cmdq.h"
#include "../../../../include/common/mhal_common.h"
#include "../pub/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "ms_platform.h"
#include <linux/types.h>

typedef u32 drvCmdqIPSupport_e;

typedef u32 drvCcmdqId_e;

typedef enum
{
    E_DRVCMDQ_BYTE_SEL_ALL = 0,
    E_DRVCMDQ_BYTE_SEL_HBYTE = 1,
    E_DRVCMDQ_BYTE_SEL_LBYTE = 2,
} DRV_CMDQ_ByteSel_e;

struct CmdqPollTimeRegInfo_s
{
    u32 nCmdqCtlReg;
    u32 nDummyReg;
    u32 nInitDone;
};

typedef struct CmdqPollTimeRegInfo_s CmdqPollTimeRegInfo_t;

struct CmdqBufferInfor_s
{
    ss_miu_addr_t BufPhy;
    void *BufVir;
    u32 nBufSize;
};

typedef struct CmdqBufferInfor_s CmdqBufferInfor_t;

struct CmdqQueInfor_s
{
    ss_miu_addr_t pBufStart;
    ss_miu_addr_t pBufEnd;
    ss_miu_addr_t pBufWrite;
    ss_miu_addr_t pBufReadHw;
    ss_miu_addr_t pBufFireWriteHw;
    ss_miu_addr_t pBufLastFireWriteHw;
    bool bIncreaseCount;
    u32 nCurCmdCount;
    u32 nTotalCmdCount;
};

typedef struct CmdqQueInfor_s CmdqQueInfor_t;

struct CmdqInterfacePriv_s
{
    u8 bUsed;
    u8 bFirstFireDone;
    drvCcmdqId_e CmdqIpId;
    drvCmdqIPSupport_e nCmdqDrvIpId;
    bool bForceRIU;
    u32 nCmdMode;
    long unsigned int nCmdqRiuBase;
    u32 nCmdqIrq;
    bool nCmdqIsIrqReq;
    CamOsMutex_t tCmdqMutex;
    CmdqBufferInfor_t tCmdqBuf;
    CmdqQueInfor_t tCmdqInfo;
    CamOsTsem_t tIrqWaitSem;
    MHAL_CMDQ_CmdqIsrCallBack pCmdqIsrCallBack;
    void *pIsrCbData;
    bool bBufSource;
    MHAL_CMDQ_CmdqIsrRunCmdCallBack pCmdqIsrRunCmdCallBack;
    void *pRunCmdIsrCbData;
};

typedef struct CmdqInterfacePriv_s CmdqInterfacePriv_t;

typedef unsigned int DRVCMDQ_RESULT;

CmdqInterfacePriv_t *MDrvCmdqInit(drvCcmdqId_e eCmdId, int nMode);

void MDrvCmdqSetBufInfo(CmdqInterfacePriv_t *pPrivData);

CmdqInterfacePriv_t *MDrvGetCmdqPrivateDataByCmdqId(drvCcmdqId_e eCmdId);

s32 MdrvCmdqGetFreeId(s32 nCmdqId);

MS_S32 MdrvCmdqGetBridgeFreeId(MHAL_CMDQ_BridgeIP_e bridgeIp);

void MdrvCmdqReleaseId(s32 nCmdqId);

void MDrvRelesaeCmdqService(CmdqInterfacePriv_t *pPrivData);

int MDrvRelesaeTrigBus(void *pPriv);

u32 MDrvCmdqCheckBufferAvail(void *pPriv, u32 nCmdqNum);

s32 MDrvCmdqWriteCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask);

u32 MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, u16 u16Size);

s32 MDrvCmdqWriteCommand(void *pPriv, u32 reg_addr, u16 value);

u32 MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, u16 u16Size);

s32 MDrvCmdqPollEqCommandMask(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq);

s32 MDrvCmdqWaitCommand(void *pPriv, u8 nTrigEvnt);

s32 MDrvCmdqKickOfftCommand(void *pPriv);

bool MDrvCmdqIsIdle(void *pPriv);

s32 MDrvAbortCmdqCommand(void *pPriv);

s32 MDrvCmdqWriteDummyRegister(void *pPriv, u16 nValue);

u16 MDrvCmdqReadDummyRegister(void *pPriv);

void MDrvCmdqAnalysisCrashCommand(void *pPriv, u32 command_63_56_bit, u32 command_55_32_bit, u32 command_31_16_bit, u32 command_15_0_bit, bool dump_mode);

u16 MDrvCmdqReadIrqStatus(void *pPriv);

s32 MDrvCmdqResetEngine(void *pPriv);

s32 MDrvCmdqCmdDelay(void *pPriv, u32 nTimens);

s32 MDrvCmdqSetTimeout(void *pPriv, u32 nTimeNs);

u32 MDrvCmdqGetCurrentCmdqNumber(void *pPriv);

s32 MDrvCmdqPollEqCommandMaskByTime(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, bool bPollEq, u32 nTimeNs);

int MDrvCmdqGetHWNum(void);

u32 MDrvCmdqGetAppEventDummyRegAddr(void *pPriv);

u32 MDrvCmdqGetSWDummyRegAddr(void *pPriv);

u16 MDrvCmdqEarlyRunIsIdle(drvCcmdqId_e eCmdId);

s32 MDrvCmdqDirectModeEarlyRun(drvCcmdqId_e eCmdId, ss_miu_addr_t u32CmdqBufPhyAddr, long unsigned int u32CmdqBufSize);

s32 MDrvCmdqDirectModeEarlyRunStop(drvCcmdqId_e eCmdId);

s32 MDrvCmdqAddByteModeCmd(drvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel_e eByteSel, void *pCmdqBuf);

s32 MDrvCmdqHostControlSlave(void *pPriv, void *buf_vir, ss_miu_addr_t buf_miu, u32 cmd_num, s32 slave_id);

s32 MDrvCmdqHostAddWaitSlaveIdle(void *pPriv, s32 slave_id);

void MDrvCmdqAllInit(void);

void MDrvCmdqAllDeInit(void);

void MDrvCmdqMainInit(void);

void MDrvCmdqMainDeInit(void);

void MDrvCmdqGetBankAddr(void *pPriv, u32 *pu32BankAddr);

CmdqInterfacePriv_t *MdrvGetCmdqMemScriptPrivData(u32 u32MemScriptIndex);

s32 MdrvReleaseCmdqMemScriptPrivData(void *pPriv);

s32 MDrvCmdqEnableRunCmdInt(void *pPriv, bool bEn);

s32 MDrvCmdqWriteCommandMaskWithInt(void *pPriv, u32 reg_addr, u16 value, u16 write_mask, u8 nIntSel);

#endif
