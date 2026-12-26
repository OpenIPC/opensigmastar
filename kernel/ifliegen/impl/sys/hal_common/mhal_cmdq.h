#ifndef _MHAL_CMDQ_H_
#define _MHAL_CMDQ_H_

typedef struct MHAL_CMDQ_Apis_s MHAL_CMDQ_Apis_t;
typedef struct MHAL_CMDQ_BufDescript_s MHAL_CMDQ_BufDescript_t;
typedef struct MHAL_CMDQ_BurstWriteBufInfo_s MHAL_CMDQ_BurstWriteBufInfo_t;
typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;
typedef struct MHAL_CMDQ_MemMultiCmdBufMask_s MHAL_CMDQ_MemMultiCmdBufMask_t;
typedef struct MHAL_CMDQ_MultiCmdBufMask_s MHAL_CMDQ_MultiCmdBufMask_t;
typedef struct MHAL_CMDQ_MultiCmdBuf_s MHAL_CMDQ_MultiCmdBuf_t;
typedef struct MHAL_CMDQ_MultiX32CmdBufMask_s MHAL_CMDQ_MultiX32CmdBufMask_t;

#include "cam_os_wrapper.h"
#include "mhal_common.h"

typedef enum
{
    E_CMDQ_EARLYRUN_BUSY = 48221,
    E_CMDQ_EARLYRUN_DONE = 37008,
} MHAL_CMDQ_EarlyRunStatus_e;

typedef enum
{
    E_MHAL_CMDQ_TYPE_ASIC = 0,
    E_MHAL_CMDQ_TYPE_MEMSCRIPT = 1,
    E_MHAL_CMDQ_TYPE_MAX = 2,
} MHAL_CMDQ_TYPE_e;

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
    E_MHAL_CMDQEVE_BDMA0_TRIG = 30,
    E_MHAL_CMDQEVE_BDMA1_TRIG = 31,
    E_MHAL_CMDQEVE_MIPI_TX_CSI_INT = 32,
    E_MHAL_CMDQEVE_JPE0_TRIG = 33,
    E_MHAL_CMDQEVE_JPE1_TRIG = 34,
    E_MHAL_CMDQEVE_JPD0_TRIG = 35,
    E_MHAL_CMDQEVE_JPD1_TRIG = 36,
    E_MHAL_CMDQEVE_DISP_0_INT = 37,
    E_MHAL_CMDQEVE_DISP_1_INT = 38,
    E_MHAL_CMDQEVE_DISP_2_INT = 39,
    E_MHAL_CMDQEVE_LDC_FEYE_TRIG0 = 40,
    E_MHAL_CMDQEVE_LDC_FEYE_TRIG1 = 41,
    E_MHAL_CMDQEVE_SC_LV_TRIG0 = 42,
    E_MHAL_CMDQEVE_SC_LV_TRIG1 = 43,
    E_MHAL_CMDQEVE_SC_LV_TRIG2 = 44,
    E_MHAL_CMDQEVE_SC_LV_TRIG3 = 45,
    E_MHAL_CMDQEVE_SC_LV_TRIG4 = 46,
    E_MHAL_CMDQEVE_SC_LV_TRIG5 = 47,
    E_MHAL_CMDQEVE_SC_LV_TRIG6 = 48,
    E_MHAL_CMDQEVE_SC_LV_TRIG7 = 49,
    E_MHAL_CMDQEVE_ROT_IRQ = 50,
    E_MHAL_CMDQEVE_ISP0_GP_INT0 = 51,
    E_MHAL_CMDQEVE_ISP0_GP_INT1 = 52,
    E_MHAL_CMDQEVE_ISP0_GP_INT2 = 53,
    E_MHAL_CMDQEVE_ISP0_GP_INT3 = 54,
    E_MHAL_CMDQEVE_ISP0_GP_INT4 = 55,
    E_MHAL_CMDQEVE_ISP1_GP_INT0 = 56,
    E_MHAL_CMDQEVE_ISP1_GP_INT1 = 57,
    E_MHAL_CMDQEVE_ISP1_GP_INT2 = 58,
    E_MHAL_CMDQEVE_ISP1_GP_INT3 = 59,
    E_MHAL_CMDQEVE_ISP1_GP_INT4 = 60,
    E_MHAL_CMDQEVE_ISP0_SSM_INT = 61,
    E_MHAL_CMDQEVE_ISP1_SSM_INT = 62,
    E_MHAL_CMDQEVE_DSP_TRIG0 = 63,
    E_MHAL_CMDQEVE_DSP_TRIG1 = 64,
    E_MHAL_CMDQEVE_DSP_TRIG2 = 65,
    E_MHAL_CMDQEVE_DSP_TRIG3 = 66,
    E_MHAL_CMDQEVE_DSP_TRIG4 = 67,
    E_MHAL_CMDQEVE_DSP_TRIG5 = 68,
    E_MHAL_CMDQEVE_DSP_TRIG6 = 69,
    E_MHAL_CMDQEVE_DSP_TRIG7 = 70,
    E_MHAL_CMDQEVE_MHE_INT0 = 71,
    E_MHAL_CMDQEVE_MHE_INT1 = 72,
    E_MHAL_CMDQEVE_IVE_TRIG = 73,
    E_MHAL_CMDQEVE_CMDQ_0_INT2 = 74,
    E_MHAL_CMDQEVE_CMDQ_1_INT2 = 75,
    E_MHAL_CMDQEVE_CMDQ_DIG_INT2 = 76,
    E_MHAL_CMDQEVE_CMDQ_CMD0_INT2 = 77,
    E_MHAL_CMDQEVE_CMDQ_CMD1_INT2 = 78,
    E_MHAL_CMDQEVE_CMDQ_ISP0_INT2 = 79,
    E_MHAL_CMDQEVE_CMDQ_ISP1_INT2 = 80,
    E_MHAL_CMDQEVE_CMDQ_VEN_INT2 = 81,
    E_MHAL_CMDQEVE_DISP_WDMA_0_INT = 82,
    E_MHAL_CMDQEVE_ISPVSYNC = 83,
    E_MHAL_CMDQEVE_DISP0_INT = 84,
    E_MHAL_CMDQEVE_DISP1_INT = 85,
    E_MHAL_CMDQEVE_BDMA_TRIG = 86,
    E_MHAL_CMDQEVE_CODEC_INT = 87,
    E_MHAL_CMDQEVE_WDMA0_DONE = 88,
    E_MHAL_CMDQEVE_WDMA1_DONE = 89,
    E_MHAL_CMDQEVE_WDMA2_DONE = 90,
    E_MHAL_CMDQEVE_WDMA3_DONE = 91,
    E_MHAL_CMDQEVE_ISP_VSYNC_TRIG = 99,
    E_MHAL_CMDQEVE_ISP_CMDQ_DONE = 100,
    E_MHAL_CMDQEVE_BDMA2_TRIG = 101,
    E_MHAL_CMDQEVE_HVP_TRIG = 102,
    E_MHAL_CMDQEVE_CVS_TRIG = 103,
    E_MHAL_CMDQEVE_VGE_TRIG = 104,
    E_MHAL_CMDQEVE_IPU_TRIG0 = 105,
    E_MHAL_CMDQEVE_IPU_TRIG1 = 106,
    E_MHAL_CMDQEVE_VDEC_ROT_INT = 107,
    E_MHAL_CMDQEVE_DC_INT = 108,
    E_MHAL_CMDQEVE_LCD_INT = 109,
    E_MHAL_CMDQEVE_VENC0_INT = 110,
    E_MHAL_CMDQEVE_VENC1_INT = 111,
    E_MHAL_CMDQEVE_DISP_3_INT = 112,
    E_MHAL_CMDQEVE_DISP_4_INT = 113,
    E_MHAL_CMDQEVE_IP_MAX = 114,
} MHAL_CMDQ_EventId_e;

typedef enum
{
    E_MHAL_CMDQ_MIPI_TX_CSI = 1,
    E_MHAL_CMDQ_DISP0 = 2,
    E_MHAL_CMDQ_DISP1 = 3,
    E_MHAL_CMDQ_DISP2 = 4,
    E_MHAL_CMDQ_I2C = 5,
    E_MHAL_CMDQ_IVE = 6,
    E_MHAL_CMDQ_BDMA = 7,
    E_MHAL_CMDQ_SCL0 = 8,
    E_MHAL_CMDQ_SCL1 = 9,
    E_MHAL_CMDQ_SCL_JPE0 = 10,
    E_MHAL_CMDQ_SCL_JPE1 = 11,
    E_MHAL_CMDQ_SCL_YUV0 = 12,
    E_MHAL_CMDQ_SCL_YUV1 = 13,
    E_MHAL_CMDQ_LDC0 = 14,
    E_MHAL_CMDQ_LDC1 = 15,
    E_MHAL_CMDQ_ISP0 = 16,
    E_MHAL_CMDQ_ISP0_RDMA = 17,
    E_MHAL_CMDQ_VIF0 = 18,
    E_MHAL_CMDQ_ISP1 = 19,
    E_MHAL_CMDQ_ISP1_RDMA = 20,
    E_MHAL_CMDQ_VIF1 = 21,
    E_MHAL_CMDQ_VENC0 = 22,
    E_MHAL_CMDQ_VENC1 = 23,
    E_MHAL_CMDQ_SCL_RDMA0 = 30,
    E_MHAL_CMDQ_SCL_MAPCONV = 31,
    E_MHAL_CMDQ_DISP_WBC = 32,
    E_MHAL_CMDQ_ISP_IQ = 33,
    E_MHAL_CMDQ_VENC_SCL_SAD = 34,
    E_MHAL_CMDQ_JPE_GOP = 35,
    E_MHAL_CMDQ_BRIDGE_IP_MAX = 36,
} MHAL_CMDQ_BridgeIP_e;

typedef enum
{
    E_MHAL_CMDQ_RUN_CMD_INT_SEL0 = 0,
    E_MHAL_CMDQ_RUN_CMD_INT_SEL1 = 1,
    E_MHAL_CMDQ_RUN_CMD_INT_SEL2 = 2,
    E_MHAL_CMDQ_RUN_CMD_INT_SEL3 = 3,
    E_MHAL_CMDQ_RUN_CMD_INT_MAX = 4,
} MHAL_CMDQ_RunCmdIntSel_e;

struct MHAL_CMDQ_BufDescript_s
{
    MS_U32 u32CmdqBufSize;
    MS_U16 u32CmdqBufSizeAlign;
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

struct MHAL_CMDQ_MultiX32CmdBufMask_s
{
    MS_U32 u32RegAddr;
    MS_U32 u32RegValue;
    MS_U32 u32Mask;
};

typedef struct MHAL_CMDQ_MultiX32CmdBufMask_s MHAL_CMDQ_MultiX32CmdBufMask_t;

struct MHAL_CMDQ_MemMultiCmdBufMask_s
{
    MS_U16 u16Dummy;
    MS_U32 u32RegAddr;
    MS_U16 u16RegValue;
    MS_U16 u16Mask;
};

typedef struct MHAL_CMDQ_MemMultiCmdBufMask_s MHAL_CMDQ_MemMultiCmdBufMask_t;

typedef struct
{
    MS_U8 u8CmdqMmapGid;
    MS_U8 u8CmdqMmapLayer;
    MS_U8 u8CmdqMmapMiuNo;
    MS_U8 u8CmdqMmapCMAHid;
    ss_miu_addr_t nCmdqMmapMiuAddr;
    void *pCmdqMmapVirAddr;
    MS_U32 u32CmdqMmapSize;
    MS_U32 u32CmdqMmapAlign;
    MS_U32 u32CmdqMmapMemoryType;
    MS_S32 (*AllocMma)(MS_U8 *, MS_U32, MS_PHYADDR *, long unsigned int *);
    MS_S32 (*FreeMma)(MS_PHYADDR, long unsigned int *);
} MHAL_CMDQ_Mmap_Info_t;

typedef struct MHAL_CMDQ_CmdqInterface_s MHAL_CMDQ_CmdqInterface_t;

typedef void (*MHAL_CMDQ_ISR_RUN_CMD_CALL_BACK)(MS_U32, MHAL_CMDQ_RunCmdIntSel_e, void *);

typedef void (*MHAL_CMDQ_ISR_CALL_BACK)(MS_U32, void *);

struct MHAL_CMDQ_CmdqInterface_s
{
    MS_S32 (*MHAL_CMDQ_CheckBufAvailable)(MHAL_CMDQ_CmdqInterface_t *, MS_U32);
    MS_S32 (*MHAL_CMDQ_WriteDummyRegCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U16);
    MS_S32 (*MHAL_CMDQ_ReadDummyRegCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U16 *);
    MS_S32 (*MHAL_CMDQ_WriteRegCmdqMask)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16);
    MS_U32 (*MHAL_CMDQ_WriteRegCmdqMaskMulti)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MultiCmdBufMask_t *, MS_U16);
    MS_U32 (*MHAL_MemCMDQ_WriteRegCmdqMaskMulti)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MemMultiCmdBufMask_t *, MS_U16);
    MS_S32 (*MHAL_CMDQ_WriteRegCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16);
    MS_S32 (*MHAL_CMDQ_WriteRegX32Cmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U32);
    MS_S32 (*MHAL_CMDQ_WriteRegX32CmdqMask)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U32, MS_U32);
    MS_U32 (*MHAL_CMDQ_WriteRegX32CmdqMulti)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MultiCmdBuf_t *, MS_U16);
    MS_U32 (*MHAL_CMDQ_WriteRegX32CmdqMaskMulti)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MultiX32CmdBufMask_t *, MS_U16);
    MS_U32 (*MHAL_CMDQ_WriteRegCmdqMulti)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_MultiCmdBuf_t *, MS_U16);
    MS_S32 (*MHAL_CMDQ_CmdqPollRegBits)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16, MS_BOOL);
    MS_S32 (*MHAL_CMDQ_PollRegX32Bits)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U32, MS_U32, MS_BOOL);
    MS_S32 (*MHAL_CMDQ_CmdqAddWaitEventCmd)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_EventId_e);
    MS_S32 (*MHAL_CMDQ_CmdqAbortBuffer)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_CmdqResetEngine)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_RegisterIsrCallBack)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_ISR_CALL_BACK, void *);
    MS_S32 (*MHAL_CMDQ_DeleteIsrCallBack)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_ReadStatusCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_U32 *);
    MS_S32 (*MHAL_CMDQ_KickOffCmdq)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_ClearTriggerEvent)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_IsCmdqEmptyIdle)(MHAL_CMDQ_CmdqInterface_t *, MS_BOOL *);
    VOID *pCtx;
    MS_S32 (*MHAL_CMDQ_EnableIdleNotifyCmdq)(MHAL_CMDQ_CmdqInterface_t *, MS_BOOL);
    MS_S32 (*MHAL_CMDQ_ByIdClrGroupIrq2)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_CmdDelay)(MHAL_CMDQ_CmdqInterface_t *, MS_U32);
    MS_S32 (*MHAL_CMDQ_SetTimeout)(MHAL_CMDQ_CmdqInterface_t *, MS_U32);
    MS_U32 (*MHAL_CMDQ_GetCurrentCmdqNumber)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_CmdqPollRegBits_ByTime)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16, MS_BOOL, MS_U32);
    MS_S32 (*MHAL_CMDQ_GetAppEventDummyRegAddr)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_CmdqGetSWDummyRegAddr)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_SetWeight)(MHAL_CMDQ_CmdqInterface_t *, MS_U32);
    MS_S32 (*MHAL_CMDQ_GetBankAddress)(MHAL_CMDQ_CmdqInterface_t *, MS_U32 *);
    MS_S32 (*MHAL_CMDQ_RegisterRunCmdIsrCallBack)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_ISR_RUN_CMD_CALL_BACK, void *);
    MS_S32 (*MHAL_CMDQ_DeleteRunCmdIsrCallBack)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_KickOffMemScriptCmdq)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_CmdqInterface_t *);
    MS_U32 (*MHAL_CMDQ_GetCurPos)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_MemCmdqAbortBuf)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_SeekToNextWritePos)(MHAL_CMDQ_CmdqInterface_t *, MS_U32);
    MS_S32 (*MHAL_CMDQ_GetMemCmdqUsedSize)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*MHAL_CMDQ_MemCmdqAddWaitEventCmd)(MHAL_CMDQ_CmdqInterface_t *, MHAL_CMDQ_EventId_e);
    MS_S32 (*MHAL_CMDQ_MemCmdqPollRegBits)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16, MS_BOOL);
    void *(*MHAL_CMDQ_BurstWriteGetBuf)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U32);
    MS_S32 (*MHAL_CMDQ_BurstWritePutBuf)(MHAL_CMDQ_CmdqInterface_t *, void *);
    MHAL_CMDQ_TYPE_e eCmdqType;
};

struct MHAL_CMDQ_BurstWriteBufInfo_s
{
    void *pCurPosition;
    void *pRingbufStart;
    void *pRingbufEnd;
    void *pBurstBufStart;
    void *pBurstBufEnd;
};

typedef struct MHAL_CMDQ_BurstWriteBufInfo_s MHAL_CMDQ_BurstWriteBufInfo_t;

struct MHAL_CMDQ_Apis_s
{
    MHAL_CMDQ_EarlyRunStatus_e (*mhal_cmdq_GetEarlyRunStatus)(MS_S32);
    MS_S32 (*mhal_cmdq_DirectModeEarlyRun)(MS_S32, MHAL_CMDQ_Mmap_Info_t *);
    MS_S32 (*mhal_cmdq_DirectModeEarlyRunStop)(MS_S32);
    MS_U32 (*mhal_cmdq_GetCmdqHwNumber)(void);
    MS_S32 (*mhal_cmdq_GetBridgeFreeId)(MHAL_CMDQ_BridgeIP_e);
    MS_S32 (*mhal_cmdq_GetFreeId)(void);
    MS_S32 (*mhal_cmdq_GetSpecificId)(MS_S32);
    void (*mhal_cmdq_ReleaseId)(MS_S32);
    MS_S32 (*mhal_cmdq_InitCmdqMmapInfo)(MHAL_CMDQ_Mmap_Info_t *);
    MS_S32 (*mhal_cmdq_DeinitCmdqMmapInfo)(void);
    MHAL_CMDQ_CmdqInterface_t *(*mhal_cmdq_GetSysCmdqService)(MS_S32, MHAL_CMDQ_BufDescript_t *, MS_BOOL);
    MHAL_CMDQ_CmdqInterface_t *(*mhal_cmdq_CreateMemoryScriptCmdq)(MHAL_CMDQ_BufDescript_t *);
    MS_S32 (*mhal_cmdq_DestoryMemoryScriptCmdq)(MHAL_CMDQ_CmdqInterface_t *);
    MS_S32 (*mhal_cmdq_GetMemCmdqBufAddr)(MHAL_CMDQ_CmdqInterface_t *, ss_miu_addr_t *);
    MHAL_CMDQ_CmdqInterface_t *(*mhal_cmdq_GetSysCmdqServiceBufferDirectMode)(MS_S32, MS_BOOL);
    void (*mhal_cmdq_ReleaseSysCmdqService)(MS_S32);
    void (*mhal_cmdq_ReleaseSysCmdqServiceBufferDirectMode)(MS_S32);
    MS_S32 (*mhal_cmdq_HostControlSlave)(MHAL_CMDQ_CmdqInterface_t *, void *, ss_miu_addr_t, MS_U32, MS_S32);
    MS_S32 (*mhal_cmdq_HostAddWaitSlaveIdle)(MHAL_CMDQ_CmdqInterface_t *, MS_S32);
    MS_S32 (*mhal_cmdq_EnableRunCmdInt)(MHAL_CMDQ_CmdqInterface_t *, MS_BOOL);
    MS_S32 (*mhal_cmdq_WriteRegCmdqMaskWithInt)(MHAL_CMDQ_CmdqInterface_t *, MS_U32, MS_U16, MS_U16, MHAL_CMDQ_RunCmdIntSel_e);
    MS_S32 (*mhal_cmdq_SetImiMode)(MS_S32, MS_BOOL);
    MS_S32 (*mhal_cmdq_Suspend)(void);
    MS_S32 (*mhal_cmdq_Resume)(void);
    s32 (*mhal_cmdq_SetTimeoutByPriv)(void *, u32);
    void (*mhal_cmdq_AnalysisCrashCommand)(void *, u32, u32, u32, u32, void *);
    u32 (*hal_cmdq_ReadPointer)(u32);
    u32 (*hal_cmdq_BuffReadPointer)(u32);
    u32 (*hal_cmdq_ErrorCommand)(u32, u32);
    void (*hal_cmdq_SetIsrMsk)(u32, u32);
    u16 (*hal_cmdq_GetIsrMsk)(u32);
    s32 (*mhal_cmdq_SetPtsFrameIdx)(MHAL_CMDQ_CmdqInterface_t *, u8);
    u32 (*hal_cmdq_GetPtsCounterVal)(MS_U32);
    s32 (*hal_cmdq_GetPtsFifoItem)(MS_U32, u32 *, u8 *);
    s32 (*hal_cmdq_PopPtsFifoItem)(MS_U32);
    void (*drv_cmdq_LockBuf)(MS_BOOL);
};

typedef struct MHAL_CMDQ_Apis_s MHAL_CMDQ_Apis_t;

MHAL_CMDQ_Apis_t *MHAL_CMDQ_GetApis(void);

#endif
