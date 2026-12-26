#ifndef _TOP_RISC_IF_H_
#define _TOP_RISC_IF_H_


#include "drv_types.h"
#include "hal_venc_common.h"
#include "mhve_def.h"

typedef struct
{
    uint64 u64BaseAddr;
    uint32 u32Size;
    uint32 u32ReadPtr;
    char reserve[48];
    uint32 u32WritePtr;
    char reserve2[60];
} ST_BSP_RING_ENTRY;

typedef struct
{
    char *pu8Fmt;
    char *pu8Func;
    uint32 u32Line;
    uint32 u32Param[8];
    uint32 u32FloatParam[5];
} __attribute__((aligned(64))) ST_DUMP_LOG_FORMAT;

typedef struct
{
    uint32 u32ReadPtr;
    char reserve[60];
    uint32 u32WritePtr;
    uint32 u32LaterWritePtr;
    char reserve2[56];
    uint32 u32UartLogEn;
    uint32 u32DumpLogEn;
    uint32 u32LogLevel;
    void *pVirBaseAddr;
    uint32 u32BaseAddr;
    uint32 u32EndAddr;
} __attribute__((aligned(64))) ST_DUMP_LOG_ENTRY;

typedef struct
{
    u32 u32MagicNum;
    ST_VENC_BUF stRegBuf;
    ST_VENC_BUF stDumpRegBuf;
    ST_VENC_BUF stFrameDumpBuf;
    ST_VENC_BUF stTopRiscBuf;
    ST_VENC_BUF stVencCtrlBuf;
    ST_VENC_BUF stRiskItcmBuf;
    ST_VENC_BUF stRiskDtcmBuf;
    ST_VENC_BUF stRamLogBuf;
    ST_VENC_BUF stTraceBuf;
    ST_VENC_BUF stEntropyBuf1;
    ST_VENC_BUF stRdoCdfInitValBuf;
    ST_VENC_BUF stEntropyCdfInitValBuf;
    ST_VENC_BUF stTraceDumpEventBuf;
    ST_VENC_BUF stTraceDumpBusBuf;
    ST_VENC_BUF stTopRiscCmdBuf;
    ST_VENC_BUF stTopRiscInitCmdBuf;
    ST_VENC_BUF stTopRiscDumpRegBuf;
    ST_VENC_BUF stTopRiscWorkBuf;
    ST_VENC_BUF stTopRiscDumpLogBuf;
    ST_VENC_BUF stTopRiscProcTimeoutLogBuf;
    ST_VENC_BUF stRcParamBuf;
    ST_VENC_BUF stRcCfgBuf;
    ST_VENC_BUF stAlgLutBuf;
    uint16 u16GroupRegisterNum;
    uint16 u16ChnRegisterNum;
    uint32 u32WorkBufSizePerChn;
    uint32 u32RiscClkRate;
    uint32 u32RgnBufSize;
    char s8TagInArm[64];
} ST_TOP_RISC_INIT_PARAM;

typedef struct
{
    union
    {
        struct
        {
            uint8 u8StatusSync : 1;
            uint8 u8Reserved : 7;
            uint8 u8CtxId : 8;
            E_TOP_RISC_CMD eTopRiscCmd : 8;
        };
        uint32 u32Val;
    };
} ST_TOP_RISC_CMD_TO_ARM;

typedef struct
{
    union
    {
        struct
        {
            uint8 u8ExtraCmdVaild : 1;
            uint32 u32Reserved : 31;
        };
        uint32 u32Val;
    };
} ST_TOP_RISC_EXTRA_CMD_WITH_ARM;

typedef enum
{
    E_TOP_RISC_DEV_EXTRA_CMD_NULL = 0,
    E_TOP_RISC_DEV_EXTRA_CMD_FLUSH_ALL_TASK = 1,
} E_TOP_RISC_DEV_EXTRA_CMD;

typedef struct
{
    union
    {
        struct
        {
            uint8 u8DevExtraCmdVaild : 1;
            uint32 u32Reserved : 23;
            E_TOP_RISC_DEV_EXTRA_CMD eDevExtraCmdTpye : 8;
        };
        uint32 u32Val;
    };
} ST_TOP_RISC_DEV_EXTRA_CMD_WITH_ARM;

#endif
