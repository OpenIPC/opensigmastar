#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_FWRISCVIF_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_FWRISCVIF_H_


typedef struct
{
    short unsigned int u16LambdaLut[64];
    unsigned char u8GradientLut[16];
    unsigned char u8DeltaQpLut[17];
} __attribute__((aligned(4))) ST_AlgLutTable;

typedef enum
{
    E_FW_RISCV_STATUS_ININ_FAIL = 1,
    E_FW_RISCV_STATUS_ININ = 2,
    E_FW_RISCV_STATUS_FIRE = 3,
    E_FW_RISCV_STATUS_FRAME_START = 4,
    E_FW_RISCV_STATUS_RE_ENCODE = 5,
    E_FW_RISCV_STATUS_FRAME_DONE = 6,
    E_FW_RISCV_STATUS_FRAME_ABORT = 7,
    E_FW_RISCV_STATUS_PRE_RESET = 8,
    E_FW_RISCV_STATUS_MAX = 15,
} E_FW_RISCV_STATUS;

typedef enum
{
    E_FRAME_STATUS_NO_ERROR = 0,
    E_FRAME_STATUS_RING_BUFF_OVERFLOW_HW = 1,
    E_FRAME_STATUS_RING_STATUS_OVERFLOW_HW = 2,
    E_FRAME_STATUS_IFC_ERR_HW = 3,
    E_FRAME_STATUS_PRE_CHN_ERROR_SW = 4,
    E_FRAME_STATUS_ENTRY_STATUS_INVALID_1ST_SW = 5,
    E_FRAME_STATUS_ENTRY_STATUS_INVALID_2ND_SW = 6,
    E_FRAME_STATUS_ENTRY_SIZE_OVERFLOW_1ST_SW = 7,
    E_FRAME_STATUS_ENTRY_SIZE_OVERFLOW_2ND_SW = 8,
    E_FRAME_STATUS_ENTRY_BUFF_OVERWRITE_1ST_SW = 9,
    E_FRAME_STATUS_ENTRY_BUFF_OVERWRITE_2ND_SW = 10,
    E_FRAME_STATUS_ENTRY_FRMIDX_INVALID_SW = 11,
    E_FRAME_STATUS_ENTRY_CHNIDX_INVALID_SW = 12,
    E_FRAME_STATUS_ENTRY_START_ADDR_INVALID_SW = 13,
    E_FRAME_STATUS_WAIT_SCL_WRITE_SW = 14,
} E_FRAME_STATUS;

typedef struct
{
    union
    {
        struct
        {
            E_FW_RISCV_STATUS eFwRiscvStatus : 4;
            unsigned char u8ReEncodeTimes : 3;
            unsigned char u8StatusSync : 1;
            unsigned char u8FlushCmd : 1;
        };
        unsigned int u32Value;
    };
} ST_FwRiscStatus;

typedef struct
{
    union
    {
        struct
        {
            unsigned int u32Vaild : 1;
            unsigned int u32RingMode : 1;
            unsigned int u32InputIfc : 1;
            unsigned int u32ScdnOutput : 1;
            unsigned int u32CtrlId : 4;
            unsigned int u32SclFrameIdx : 8;
            unsigned int u32CtxFrames : 2;
            unsigned int u32SclChannelIdx : 6;
            unsigned int u32CtxIdx : 6;
            unsigned int u32Reserved : 2;
        };
        unsigned int u32EncBasicInfo;
    };
    union
    {
        struct
        {
            unsigned int u32PrevCtxIdx : 8;
            unsigned int u32FrameRate : 7;
            unsigned int u32Reserved1 : 17;
        };
        unsigned int u32DependInfo;
    };
    unsigned int u32RegInitAddr;
    E_FRAME_STATUS eFrameStatus;
} ST_FwRiscvCmd;

typedef struct
{
    unsigned char u8UserInited;
    unsigned char u8MutiCmdEnable;
    unsigned char u8RamlogEnable;
    unsigned char u8OnlyRingChnSetBlockScl;
    short unsigned int u16RegisterNum;
    unsigned int u32RamLogAddr;
    unsigned int u32CmdqRegBase;
    unsigned int u32RiscvClk;
} __attribute__((aligned(4))) ST_FwRiscvDev;

typedef struct
{
    unsigned char u8SliceNum;
    unsigned char u8SliceHeaderBitCnt[15];
    unsigned char u8SliceHeader[15][16];
    unsigned char u8IntraRefreshFrameEn;
    unsigned char u8FrameSkip;
    unsigned char u8IntraRefreshYPosMin;
    unsigned char u8IntraRefreshYPosMax;
    unsigned char u8QpMapPingPongCnt;
    unsigned char u8MaxReEncodeTimes;
    short unsigned int u16CmdqStartAddrLow;
    short unsigned int u16CmdqStartAddrHigh;
    short unsigned int u16CmdqEndAddrLow;
    short unsigned int u16CmdqEndAddrHigh;
    short unsigned int u16CmdqBankBase;
    unsigned int u32BspThreahold;
    unsigned int u32ReEncodeRegParamAddr[4];
    unsigned int u32ReEncodeLambdaMapAddr[4];
} __attribute__((aligned(4))) ST_FwRiscvFrame;

typedef struct
{
    short unsigned int u16Lambda;
    short unsigned int u16LambdaShift;
    short unsigned int u16FullrdoLambda;
    short unsigned int u16FullrdoLambdaShift;
    short unsigned int u16MeLambda;
    short unsigned int u16MeLambdaShift;
    short unsigned int u16SaoLambdaUV;
    short unsigned int u16SaoLambdaY;
    short unsigned int u16SaoLambdaRecipUV;
    short unsigned int u16SaoLambdaRecipY;
    short unsigned int u16SaoLambdaShift;
    short unsigned int u16SaoLambdaRecipShift;
    short unsigned int u16LumaWeight;
    short unsigned int u16ChromaWeight;
    short unsigned int u16ChromaLambdaShift;
} ST_RiscLambdaParam;

typedef struct
{
    int s32Qp;
    ST_RiscLambdaParam stLambdaParam;
    int s32BppShift;
    short unsigned int u16BppLut[31];
} __attribute__((aligned(4))) ST_ReEncodeRegParam;

typedef union
{
    struct
    {
        unsigned int u32Reserved0 : 11;
        unsigned int reg_wdma_cnt_done_clr : 1;
        unsigned int reg_wdma_cnt_mode : 2;
        unsigned int reg_dma_curr_read_sel : 2;
        unsigned int u32Reserved1 : 2;
        unsigned int reg_wdma_cnt_trig : 1;
        unsigned int reg_ven_block_scl_en : 1;
        unsigned int reg_ring_entry_sel : 2;
        unsigned int reg_entry_curr_r_idx : 2;
        unsigned int reg_ring_entry_mode : 1;
        unsigned int reg_overflow_chk_en : 1;
        unsigned int reg_overflow_chk_rst : 1;
        unsigned int reg_scdn_frame_start : 1;
        unsigned int u32Reserved2 : 4;
    };
    unsigned int u32Value;
} U_RING_ENTRY_CTRL_REG;

typedef union
{
    struct
    {
        unsigned int reg_ro_wdma_frame_idx : 8;
        unsigned int reg_ro_wdma_chn_idx : 8;
        unsigned int reg_ro_overflow_status : 4;
        unsigned int reg_ro_wdma_status : 2;
        unsigned int reg_ro_entry_curr_w_idx : 2;
        unsigned int reg_ro_same_frame : 1;
        unsigned int u32Reserved0 : 1;
        unsigned int reg_wdma_cnt_done : 1;
        unsigned int u32Reserved1 : 5;
    };
    unsigned int u32Value;
} U_RING_ENTRY_STATUS_REG;

typedef struct
{
    unsigned int u32RcStatus[16];
    unsigned char u8ReEncodeTimes;
    unsigned char u8DropCnt;
    unsigned char u8WaitCmdqFailed;
    unsigned char u8HwBufStatus;
    unsigned char u8RdmaInvalid;
    short unsigned int u16RegVenRoiCnt;
    short unsigned int u16RingStartLine;
    short unsigned int u16RingEndLine;
    U_RING_ENTRY_CTRL_REG uEntryCtrl[8];
    U_RING_ENTRY_STATUS_REG uEntryStatus[8];
    unsigned int u32WdmaYStart[8];
    unsigned int u32WdmaYSize[8];
    unsigned int u32WdmaCStart[8];
    unsigned int u32WdmaCSize[8];
    unsigned int u32WdmaCurrAddrY[8];
    unsigned int u32RdmaCurrAddrY[8];
    unsigned int u32WdmaCurrAddrC[8];
    unsigned int u32RdmaCurrAddrC[8];
    E_FRAME_STATUS eFrameStatus;
    unsigned int u32FrameCycle;
} __attribute__((aligned(4))) ST_FwRiscvFrameDump;

typedef union
{
    struct
    {
        unsigned int u32BlockSclEn : 1;
        unsigned int u32YPayloadSafetySize : 12;
        unsigned int u32YHeaderSafetySize : 8;
        unsigned int u32CHeaderSafetySize : 6;
        unsigned int u32RingChnIfc : 1;
        unsigned int u32Reserved : 4;
    };
    unsigned int u32Data;
} U_VEN_BLOCK_SCL_REG;

static const short unsigned int g_u16MutiCmdRegOffset[8];

#endif
