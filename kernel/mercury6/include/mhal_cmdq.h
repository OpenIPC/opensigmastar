#ifndef _MHAL_CMDQ_H_
#define _MHAL_CMDQ_H_

#include "mhal_common.h"

typedef enum
{
    E_CMDQ_EARLYRUN_BUSY = 48221,
    E_CMDQ_EARLYRUN_DONE = 37008,
} MHAL_CMDQ_EarlyRunStatus_e;

typedef enum
{
    E_CMDQ_BYTE_SEL_ALL = 0,
    E_CMDQ_BYTE_SEL_HBYTE = 1,
    E_CMDQ_BYTE_SEL_LBYTE = 2,
} MHAL_CMDQ_ByteSel_e;

typedef struct
{
    MS_U8 eTrigEvnt;
    MS_U16 nBitMask;
} MHAL_CMDQTriggerEvent_t;

typedef enum
{
    E_MHAL_CMDQ_INTATR_SINGLE = 0,
    E_MHAL_CMDQ_INTATR_SEPERATE = 1,
    E_MHAL_CMDQ_INTATR_MAX = 2,
} MHAL_CMDQ_INT_ATR_e;

typedef enum
{
    E_MHAL_CMDQEVE_DUMMY15 = 1,
    E_MHAL_CMDQEVE_DUMMY14 = 2,
    E_MHAL_CMDQEVE_DUMMY13 = 3,
    E_MHAL_CMDQEVE_DUMMY12 = 4,
    E_MHAL_CMDQEVE_DUMMY11 = 5,
    E_MHAL_CMDQEVE_DUMMY10 = 6,
    E_MHAL_CMDQEVE_DUMMY09 = 7,
    E_MHAL_CMDQEVE_DUMMY08 = 8,
    E_MHAL_CMDQEVE_DUMMY07 = 9,
    E_MHAL_CMDQEVE_DUMMY06 = 10,
    E_MHAL_CMDQEVE_DUMMY05 = 11,
    E_MHAL_CMDQEVE_DUMMY04 = 12,
    E_MHAL_CMDQEVE_DUMMY03 = 13,
    E_MHAL_CMDQEVE_DUMMY02 = 14,
    E_MHAL_CMDQEVE_DUMMY01 = 15,
    E_MHAL_CMDQEVE_DUMMY00 = 16,
    E_MHAL_CMDQEVE_DIP_TRIG = 17,
    E_MHAL_CMDQEVE_MFE_TRIG = 18,
    E_MHAL_CMDQEVE_MHE_TRIG = 19,
    E_MHAL_CMDQEVE_DMAGEN_TRIGGER = 20,
    E_MHAL_CMDQEVE_JPE_TRIG = 21,
    E_MHAL_CMDQEVE_DMA_DONE = 22,
    E_MHAL_CMDQEVE_SC_TRIG1 = 23,
    E_MHAL_CMDQEVE_SC_TRIG0 = 24,
    E_MHAL_CMDQEVE_ISP_TRIG = 25,
    E_MHAL_CMDQEVE_LDC_TRIG = 26,
    E_MHAL_CMDQEVE_DIP_CMDQ_INT1 = 27,
    E_MHAL_CMDQEVE_DIP_INT1 = 28,
    E_MHAL_CMDQEVE_IVE_CMDQ = 29,
    E_MHAL_CMDQEVE_ISPVSYNC = 30,
    E_MHAL_CMDQEVE_DISP0_INT = 31,
    E_MHAL_CMDQEVE_DISP1_INT = 32,
    E_MHAL_CMDQEVE_BDMA_TRIG = 33,
    E_MHAL_CMDQEVE_CODEC_INT = 34,
    E_MHAL_CMDQEVE_WDMA0_DONE = 35,
    E_MHAL_CMDQEVE_WDMA1_DONE = 36,
    E_MHAL_CMDQEVE_WDMA2_DONE = 37,
    E_MHAL_CMDQEVE_WDMA3_DONE = 38,
    E_MHAL_CMDQEVE_ISP_VSYNC_TRIG = 99,
    E_MHAL_CMDQEVE_IP_MAX = 100,
} MHAL_CMDQ_EventId_e;

struct MHAL_CMDQ_BufDescript_s
{
    MS_U32 u32CmdqBufSize;
    MS_U16 u32CmdqBufSizeAlign;
    MS_U32 u32MloadBufSize;
    MS_U16 u16MloadBufSizeAlign;
};

typedef struct MHAL_CMDQ_BufDescript_s MHAL_CMDQ_BufDescript_t;

struct MHAL_CMDQ_MultiCmdBuf_s
{
    MS_U32 u32RegAddr;
    MS_U32 u32RegValue;
};

typedef struct MHAL_CMDQ_MultiCmdBuf_s MHAL_CMDQ_MultiCmdBuf_t;

struct MHAL_CMDQ_MultiCmdBufMask_s
{
    MS_U32 u32RegAddr;
    MS_U16 u16RegValue;
    MS_U16 u16Mask;
};

typedef struct MHAL_CMDQ_MultiCmdBufMask_s MHAL_CMDQ_MultiCmdBufMask_t;

struct MHAL_CMDQ_Mmap_Info_s
{
    MS_U8 u8CmdqMmapGid;
    MS_U8 u8CmdqMmapLayer;
    MS_U8 u8CmdqMmapMiuNo;
    MS_U8 u8CmdqMmapCMAHid;
    MS_U32 u32CmdqMmapPhyAddr;
    MS_U32 u32CmdqMmapVirAddr;
    MS_U32 u32CmdqMmapSize;
    MS_U32 u32CmdqMmapAlign;
    MS_U32 u32CmdqMmapMemoryType;
    MS_U8 u8MloadMmapGid;
    MS_U8 u8MloadMmapLayer;
    MS_U8 u8MloadMmapMiuNo;
    MS_U8 u8MloadMmapCMAHid;
    MS_U32 u32MloadMmapPhyAddr;
    MS_U32 u32MloadMmapVirAddr;
    MS_U32 u32MloadMmapSize;
    MS_U32 u32MloadMmapAlign;
    MS_U32 u32MloadMmapMemoryType;
};

typedef struct MHAL_CMDQ_Mmap_Info_s MHAL_CMDQ_Mmap_Info_t;

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;

typedef void (*MHAL_CMDQ_CmdqIsrCallBack)(MS_U32);

struct MHAL_CMDQ_CmdqInterface_s
{
    MS_S32 (*MHAL_CMDQ_GetNextMloadRingBufWritePtr)(MHAL_CMDQ_CmdqInterface_t *, MS_PHYADDR *);
    MS_S32 (*MHAL_CMDQ_UpdateMloadRingBufReadPtr)(MHAL_CMDQ_CmdqInterface_t *, MS_PHYADDR);
    MS_S32 (*MHAL_CMDQ_MloadCopyBuf)(MHAL_CMDQ_CmdqInterface_t *, void *, MS_U32, MS_U16, MS_PHYADDR *);
    MS_S32 (*MHAL_CMDQ_CheckBufAvailable)(MHAL_CMDQ_CmdqInterface_t *, MS_U32);
    MS_S32 (*MHAL_CMDQ_WriteDummyRegCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U16);
    MS_S32 (*MHAL_CMDQ_ReadDummyRegCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U16 *);
    MS_S32 (*MHAL_CMDQ_WriteRegCmdqMask)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16);
    MS_U32 (*MHAL_CMDQ_WriteRegCmdqMaskMulti)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MultiCmdBufMask_t *, MS_U16);
    MS_S32 (*MHAL_CMDQ_WriteRegCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16);
    MS_U32 (*MHAL_CMDQ_WriteRegCmdqMulti)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MultiCmdBuf_t *, MS_U16);
    MS_S32 (*MHAL_CMDQ_CmdqPollRegBits)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16, MS_BOOL);
    MS_S32 (*MHAL_CMDQ_CmdqAddWaitEventCmd)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_EventId_e);
    MS_S32 (*MHAL_CMDQ_CmdqAbortBuffer)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_CmdqResetEngine)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_ReadStatusCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U32 *);
    MS_S32 (*MHAL_CMDQ_KickOffCmdq)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_ClearTriggerEvent)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_IsCmdqEmptyIdle)(MHAL_CMDQ_CmdqInterface_t *, MS_BOOL *);
    VOID *pCtx;
    MS_S32 (*MHAL_CMDQ_KickOffCmdqByTag)(MHAL_CMDQ_CmdqInterface_t *, MS_U16);
    MS_S32 (*MHAL_CMDQ_CmdDelay)(MHAL_CMDQ_CmdqInterface_t *, MS_U32);
    MS_U32 (*MHAL_CMDQ_GetCurrentCmdqNumber)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_CmdqPollRegBits_ByTime)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16, MS_BOOL, MS_U32);
    MS_S32 (*MHAL_CMDQ_CmdqGetAppEventDummyRegAddr)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_SetWeight)(MHAL_CMDQ_CmdqInterface_t *, MS_U32);
    MS_S32 (*MHAL_CMDQ_CmdqRegisterIsrCallBack)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_CmdqIsrCallBack);
    MS_S32 (*MHAL_CMDQ_CmdqDeleteIsrCallBack)(MHAL_CMDQ_CmdqInterface_t *);
};

MS_S32 MHAL_CMDQ_GetFreeId(void);

MS_S32 MHAL_CMDQ_GetSpecificId(MS_S32 nCmdqId);

void MHAL_CMDQ_ReleaseId(MS_S32 nCmdqId);

MS_U32 MHAL_CMDQ_GetCmdqHWNumber(void);

MS_S32 MHAL_CMDQ_InitCmdqMmapInfo(MHAL_CMDQ_Mmap_Info_t *pCmdqMmapInfo);

MS_S32 MHAL_CMDQ_DeinitCmdqMmapInfo(void);

MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqService(MS_S32 nCmdqId, MHAL_CMDQ_BufDescript_t *pCmdqBufDesp, MS_BOOL bForceRIU);

MHAL_CMDQ_CmdqInterface_t *MHAL_CMDQ_GetSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId, MS_BOOL bForceRIU);

void MHAL_CMDQ_ReleaseSysCmdqService(MS_S32 nCmdqId);

void MHAL_CMDQ_ReleaseSysCmdqServiceBufferDirectMode(MS_S32 nCmdqId);

MS_S32 MHAL_CMDQ_HostControlSlave(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_U32 u32BufVir, MS_U32 u32BufPhy, MS_U32 u32CmdNum, MS_S32 nSlaveCmdqId);

MS_S32 MHAL_CMDQ_HostAddWaitSlaveIdle(MHAL_CMDQ_CmdqInterface_t *pCmdinf, MS_S32 nSlaveCmdqId);

#endif
