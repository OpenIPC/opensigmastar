#ifndef _MHAL_CHIP_COMMON_CMDQ_SERVICE_DRV_INC_DRV_CMDQ_H_
#define _MHAL_CHIP_COMMON_CMDQ_SERVICE_DRV_INC_DRV_CMDQ_H_

#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef enum
{
    DRV_CMDQ_INTATR_SINGLE = 0,
    DRV_CMDQ_INTATR_SEPERATE = 1,
    DRV_CMDQ_INTATR_MAX = 2,
} DRV_CMDQ_INT_ATR_e;

typedef unsigned int DrvCmdqIPSupport_e;

typedef unsigned int DrvCcmdqId_e;

typedef enum
{
    DRVCMDQ_BYTE_SEL_ALL = 0,
    DRVCMDQ_BYTE_SEL_HBYTE = 1,
    DRVCMDQ_BYTE_SEL_LBYTE = 2,
} DRV_CMDQ_ByteSel;

struct _CmdqPollTimeRegInfo_t
{
    unsigned int nCmdqCtlReg;
    unsigned int nDummyReg;
    unsigned int nInitDone;
};

typedef struct _CmdqPollTimeRegInfo_t CmdqPollTimeRegInfo_t;

struct _CmdqBufferInfor_s
{
    unsigned int BufPhy;
    unsigned int BufVir;
    unsigned int nBufSize;
};

typedef struct _CmdqBufferInfor_s CmdqBufferInfor_t;

struct _CmdqQueInfor_s
{
    unsigned char *pBufStart;
    unsigned char *pBufEnd;
    unsigned char *pBufWrite;
    unsigned char *pBufReadHw;
    unsigned char *pBufFireWriteHw;
    unsigned char *pBufLastFireWriteHw;
    unsigned int nCurCmdCount;
    unsigned int nTotalCmdCount;
};

typedef struct _CmdqQueInfor_s CmdqQueInfor_t;

struct _CmdqInterfacePriv_s
{
    unsigned char bUsed;
    unsigned char bFirstFireDone;
    DrvCcmdqId_e CmdqIpId;
    DrvCmdqIPSupport_e nCmdqDrvIpId;
    bool bForceRIU;
    unsigned int nCmdMode;
    unsigned int nCmdMiuSel;
    unsigned int nCmdqRiuBase;
    unsigned int nCmdqIrq;
    CamOsMutex_t tCmdqMutex;
    CmdqBufferInfor_t tCmdqBuf;
    CmdqQueInfor_t tCmdqInfo;
    short unsigned int nForbiddenTag[128];
    CamOsTsem_t tIrqWaitSem;
};

typedef struct _CmdqInterfacePriv_s CmdqInterfacePriv_t;

typedef unsigned int DRVCMDQ_RESULT;

CmdqInterfacePriv_t *MDrvCmdqInit(DrvCcmdqId_e eCmdId);

void MDrvCmdqSetBufInfo(CmdqInterfacePriv_t *pPrivData);

CmdqInterfacePriv_t *MDrvGetCmdqPrivateDataByCmdqId(DrvCcmdqId_e eCmdId);

int MdrvCmdqGetFreeId(int nCmdqId);

void MdrvCmdqReleaseId(int nCmdqId);

DRV_CMDQ_INT_ATR_e MdrvCmdq_GetIntAtr(void);

void MDrvRelesaeCmdqService(CmdqInterfacePriv_t *pPrivData);

unsigned int MDrvCmdqCheckBufferAvail(void *pPriv, unsigned int nCmdqNum);

int MDrvCmdqWriteCommandMask(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask);

unsigned int MDrvCmdqWriteCommandMaskMulti(void *pPriv, void *u32MultiCmdBufMask, short unsigned int u16Size);

int MDrvCmdqWriteCommand(void *pPriv, unsigned int reg_addr, short unsigned int value);

unsigned int MDrvCmdqWriteCommandMulti(void *pPriv, void *u32MultiCmdBuf, short unsigned int u16Size);

int MDrvCmdqPollEqCommandMask(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask, bool bPollEq);

int MDrvCmdqWaitCommand(void *pPriv, unsigned char nTrigEvnt);

int MDrvCmdqKickOfftCommand(void *pPriv);

int MDrvCmdqKickOfftCommandByTag(void *pPriv, short unsigned int nTagValue);

bool MDrvCmdqIsIdle(void *pPriv);

int MDrvAbortCmdqCommand(void *pPriv);

int MDrvCmdqWriteDummyRegister(void *pPriv, short unsigned int nValue);

short unsigned int MDrvCmdqReadDummyRegister(void *pPriv);

void MDrvCmdqAnalysisCrashCommand(unsigned int command_63_56_bit, unsigned int command_55_32_bit, unsigned int command_31_16_bit, unsigned int command_15_0_bit, bool dump_mode);

short unsigned int MDrvCmdqReadIrqStatus(void *pPriv);

int MDrvCmdqResetEngine(void *pPriv);

int MDrvCmdqClearTriggerEvent(void *pPriv, short unsigned int u16Event);

int MDrvCmdqCmdDelay(void *pPriv, unsigned int nTimens);

unsigned int MDrvCmdqGetCurrentCmdqNumber(void *pPriv);

int MDrvCmdqPollEqCommandMaskByTime(void *pPriv, unsigned int reg_addr, short unsigned int value, short unsigned int write_mask, bool bPollEq, unsigned int nTimeNs);

int MDrvCmdqGetHWNum(void);

unsigned int MDrvCmdqGetAppEventDummyRegAddr(void *pPriv);

short unsigned int MDrvCmdqEarlyRunIsIdle(DrvCcmdqId_e eCmdId);

int MDrvCmdqDirectModeEarlyRun(DrvCcmdqId_e eCmdId, unsigned int u32CmdqBufPhyAddr, unsigned int u32CmdqBufSize);

int MDrvCmdqDirectModeEarlyRunStop(DrvCcmdqId_e eCmdId);

int MDrvCmdqAddByteModeCmd(DrvCcmdqId_e eCmdId, DRV_CMDQ_ByteSel eByteSel, void *pCmdqBuf);

void MDrvCmdqSetWeight(void *pPriv, unsigned int nWeight);

#endif
