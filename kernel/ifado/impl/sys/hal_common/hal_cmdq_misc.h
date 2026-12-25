#ifndef _IMPL_SYS_HAL_COMMON_HAL_CMDQ_MISC_H_
#define _IMPL_SYS_HAL_COMMON_HAL_CMDQ_MISC_H_

#include "cam_os_wrapper.h"
#include "hashtable.h"
#include "mhal_cmdq.h"
#include "ms_platform.h"

struct MhalCmdqMemScriptCtx_s
{
    unsigned char bUsed;
    HasSsHtable_t hHsTable;
    MHAL_CMDQ_CmdqInterface_t CmdqInterface;
};

typedef struct MhalCmdqMemScriptCtx_s MhalCmdqMemScriptCtx_t;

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
    u8 bIncreaseCount;
    u32 nCurCmdCount;
    u32 nTotalCmdCount;
};

typedef struct CmdqQueInfor_s CmdqQueInfor_t;

struct CmdqInterfacePriv_s
{
    u8 bUsed;
    u8 bFirstFireDone;
    u8 CmdqIpId;
    u8 bForceRIU;
    u32 nCmdMode;
    u32 nCmdMiuSel;
    long unsigned int nCmdqRiuBase;
    u32 nCmdqIrq;
    u8 nCmdqIsIrqReq;
    CamOsMutex_t tCmdqMutex;
    ss_miu_addr_t nCmdqPhyBase;
    long unsigned int *pCmdqVirBase;
    CmdqBufferInfor_t tCmdqBuf;
    CmdqQueInfor_t tCmdqInfo;
    MHAL_CMDQ_CmdqIsrCallBack pCmdqIsrCallBack;
    void *pIsrCbData;
    HasSsHtable_t *phHsTable;
    u8 bPartialUpdate;
    u8 bBufSource;
    u16 u16Sequence;
    u16 u16CmdqBackIrqMask;
    MHAL_CMDQ_CmdqIsrRunCmdCallBack pCmdqIsrRunCmdCallBack;
    void *pRunCmdIsrCbData;
};

typedef struct CmdqInterfacePriv_s CmdqInterfacePriv_t;

#endif
