#ifndef _HAL_CMDQ_MISC_H_
#define _HAL_CMDQ_MISC_H_

typedef struct HAL_CMDQ_MISC_BufferInfor_s HAL_CMDQ_MISC_BufferInfor_t;
typedef struct HAL_CMDQ_MISC_BurstWriteDesc_s HAL_CMDQ_MISC_BurstWriteDesc_t;
typedef struct HAL_CMDQ_MISC_InterfacePriv_s HAL_CMDQ_MISC_InterfacePriv_t;
typedef struct HAL_CMDQ_MISC_MemScriptCtx_s HAL_CMDQ_MISC_MemScriptCtx_t;
typedef struct HAL_CMDQ_MISC_PollTimeRegInfo_s HAL_CMDQ_MISC_PollTimeRegInfo_t;
typedef struct HAL_CMDQ_MISC_QueInfor_s HAL_CMDQ_MISC_QueInfor_t;
typedef struct MHAL_CMDQ_BurstWriteBufInfo_s MHAL_CMDQ_BurstWriteBufInfo_t;
typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;

#include "cam_os_wrapper.h"
#include "mhal_cmdq.h"
#include "mhal_common.h"

struct HAL_CMDQ_MISC_MemScriptCtx_s
{
    unsigned char bUsed;
    MHAL_CMDQ_CmdqInterface_t stCmdqInterface;
};

typedef struct HAL_CMDQ_MISC_MemScriptCtx_s HAL_CMDQ_MISC_MemScriptCtx_t;

struct HAL_CMDQ_MISC_PollTimeRegInfo_s
{
    u32 nCmdqCtlReg;
    u32 nDummyReg;
    u32 nInitDone;
};

typedef struct HAL_CMDQ_MISC_PollTimeRegInfo_s HAL_CMDQ_MISC_PollTimeRegInfo_t;

struct HAL_CMDQ_MISC_BufferInfor_s
{
    ss_miu_addr_t phyBufAddr;
    void *pBufVir;
    u32 nBufSize;
};

typedef struct HAL_CMDQ_MISC_BufferInfor_s HAL_CMDQ_MISC_BufferInfor_t;

struct HAL_CMDQ_MISC_QueInfor_s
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

typedef struct HAL_CMDQ_MISC_QueInfor_s HAL_CMDQ_MISC_QueInfor_t;

struct HAL_CMDQ_MISC_BurstWriteDesc_s
{
    MHAL_CMDQ_BurstWriteBufInfo_t stBufInfo;
    MS_U8 bStart;
    u32 u32RiuAddr;
};

typedef struct HAL_CMDQ_MISC_BurstWriteDesc_s HAL_CMDQ_MISC_BurstWriteDesc_t;

struct HAL_CMDQ_MISC_InterfacePriv_s
{
    u8 bUsed;
    u8 bFirstFireDone;
    u8 u8CmdqIpId;
    u8 bForceRIU;
    u32 nCmdMode;
    u32 nCmdMiuSel;
    long unsigned int nCmdqRiuBase;
    u32 nCmdqIrq;
    u8 nCmdqIsIrqReq;
    CamOsMutex_t tCmdqMutex;
    ss_miu_addr_t nCmdqPhyBase;
    long unsigned int *pCmdqVirBase;
    HAL_CMDQ_MISC_BufferInfor_t tCmdqBuf;
    HAL_CMDQ_MISC_QueInfor_t tCmdqInfo;
    MHAL_CMDQ_ISR_CALL_BACK pCmdqIsrCallBack;
    void *pIsrCbData;
    u8 bBufSource;
    u16 u16CmdqBackIrqMask;
    MHAL_CMDQ_ISR_RUN_CMD_CALL_BACK pCmdqIsrRunCmdCallBack;
    void *pRunCmdIsrCbData;
    HAL_CMDQ_MISC_BurstWriteDesc_t stBurstWriteDesc;
};

typedef struct HAL_CMDQ_MISC_InterfacePriv_s HAL_CMDQ_MISC_InterfacePriv_t;

#endif
