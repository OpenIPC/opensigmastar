#ifndef _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6B0_SCL_INC_HAL_SCL_ST_H_
#define _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6B0_SCL_INC_HAL_SCL_ST_H_

#include "../../../common/inc/hal_scl_enum.h"

typedef enum
{
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V = 0,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_V = 1,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_V = 2,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H = 3,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_H = 4,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_H = 5,
    E_HAL_SCL_HVSP_SRAM_DUMP_NUM = 6,
} HalSclHvspSramDumpType_e;

typedef enum
{
    E_HAL_SCL_ROTATION_Off = 0,
    E_HAL_SCL_ROTATION_90 = 1,
    E_HAL_SCL_ROTATION_180 = 2,
    E_HAL_SCL_ROTATION_270 = 3,
    E_HAL_SCL_ROTATION_TYPE = 4,
} HalVpeSclRotationType_e;

typedef enum
{
    E_HAL_SCL_CLK_172M = 0,
    E_HAL_SCL_CLK_240M = 1,
    E_HAL_SCL_CLK_288M = 2,
    E_HAL_SCL_CLK_320M = 3,
    E_HAL_SCL_CLK_TYPE = 4,
} HalVpeSclClkType_e;

typedef enum
{
    E_HAL_VPE_SCL_MAIN = 0,
    E_HAL_VPE_SCL_SUB = 1,
    E_HAL_VPE_SCL_INST_NUM = 2,
} HalVpeSclInstance_e;

typedef enum
{
    E_HAL_VPE_INPUT_MODE_INVALID = 0,
    E_HAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE = 1,
    E_HAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE = 2,
    E_HAL_VPE_INPUT_MODE_REALTIME_CAM_MODE = 3,
} HalVpeTopInputMode_e;

typedef enum
{
    E_HAL_SCL_INPUT_MODE_REAL_TIME = 0,
    E_HAL_SCL_INPUT_MODE_RDMA = 1,
    E_HAL_SCL_INPUT_MODE_LDC = 2,
    E_HAL_SCL_INPUT_MODE_ROTATION = 3,
    E_HAL_SCL_INPUT_MODE_RSC = 4,
    E_HAL_SCL_INPUT_MODE_NUM = 5,
} HalSclInputPortMode_e;

typedef enum
{
    E_HAL_SCL_OUTPUT_MODE_INVALID = 0,
    E_HAL_SCL_OUTPUT_MODE_PORT0 = 1,
    E_HAL_SCL_OUTPUT_MODE_PORT1 = 2,
    E_HAL_SCL_OUTPUT_MODE_PORT2 = 4,
    E_HAL_SCL_OUTPUT_MODE_PORT3 = 8,
    E_HAL_SCL_OUTPUT_MODE_IN = 16,
    E_HAL_SCL_OUTPUT_MODE_FB = 32,
    E_HAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE = 256,
    E_HAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE = 512,
    E_HAL_SCL_OUTPUT_MODE_SCALING_3LEVEL_MODE = 1024,
    E_HAL_SCL_OUTPUT_MODE_MAX = 1025,
} HalSclOutputMode_e;

typedef enum
{
    E_HAL_SCL_OUTPUT_PORT0 = 0,
    E_HAL_SCL_OUTPUT_PORT1 = 1,
    E_HAL_SCL_OUTPUT_PORT2 = 2,
    E_HAL_SCL_OUTPUT_PORT_NUM = 3,
    E_HAL_SCL_OUTPUT_PORT3 = 3,
    E_HAL_SCL_INPUT_PORT = 4,
    E_HAL_SCL_FRAMEBUFDMA_PORT = 5,
    E_HAL_DMA_PORT_MAX = 3,
} HalVpeDmaPort_e;

typedef enum
{
    E_HAL_COMPRESS_MODE_NONE = 0,
    E_HAL_COMPRESS_MODE_SEG = 1,
    E_HAL_COMPRESS_MODE_LINE = 2,
    E_HAL_COMPRESS_MODE_FRAME = 3,
    E_HAL_COMPRESS_MODE_BUTT = 4,
} HalPixelCompressMode_e;

typedef enum
{
    E_HAL_SCL_IP_MUX_BT656 = 0,
    E_HAL_SCL_IP_MUX_ISP = 1,
    E_HAL_SCL_IP_MUX_HVSP = 2,
    E_HAL_SCL_IP_MUX_PAT_TGEN = 3,
    E_HAL_SCL_IP_MUX_RDMA = 4,
    E_HAL_SCL_IP_MUX_LDC = 5,
    E_HAL_SCL_IP_MUX_RSC = 6,
    E_HAL_SCL_IP_MUX_ROT = 7,
    E_HAL_SCL_IP_MUX_MAX = 8,
} HalSclIpMuxType_e;

typedef enum
{
    E_HAL_SCLIRQ_SCTOP_0 = 0,
    E_HAL_SCLIRQ_SCTOP_1 = 1,
    E_HAL_SCLIRQ_SCTOP_2 = 2,
    E_HAL_SCLIRQ_SCTOP_NUM = 3,
} HalSclIrqScTopType_e;

typedef enum
{
    E_HAL_SCLIRQ_CMDQ_0 = 0,
    E_HAL_SCLIRQ_CMDQ_1 = 1,
    E_HAL_SCLIRQ_CMDQ_2 = 2,
    E_HAL_SCLIRQ_CMDQ_NUM = 3,
} HalSclIrqCMDQType_e;

typedef enum
{
    E_HAL_SCL_WAITDONE_ERR = 0,
    E_HAL_SCL_WAITDONE_DMAONLY = 1,
    E_HAL_SCL_WAITDONE_MDWINONLY = 2,
    E_HAL_SCL_WAITDONE_DMAANDMDWIN = 3,
    E_HAL_SCL_WAITDONE_TYPE = 4,
} HalSclWaitDoneType_e;

typedef enum
{
    E_HAL_SCLIRQ_QUERY_VSYNC = 0,
    E_HAL_SCLIRQ_QUERY_DONE = 1,
    E_HAL_SCLIRQ_QUERY_VENCFRMST = 2,
    E_HAL_SCLIRQ_QUERY_OTHERS = 3,
    E_HAL_SCLIRQ_QUERY_IRQNUMMAX = 4,
    E_HAL_SCLIRQ_QUERY_ISPEND = 5,
    E_HAL_SCLIRQ_QUERY_AFF = 6,
    E_HAL_SCLIRQ_QUERY_MATCHLINE_0 = 7,
    E_HAL_SCLIRQ_QUERY_MATCHLINE_1 = 8,
    E_HAL_SCLIRQ_QUERY_MATCHLINE_2 = 9,
    E_HAL_SCLIRQ_QUERY_PORT_ACT = 10,
    E_HAL_SCLIRQ_QUERY_PORT_DONE = 11,
    E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_Y = 12,
    E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_C = 13,
    E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_V = 14,
    E_HAL_SCLIRQ_QUERY_WAIT_FENCE = 15,
    E_HAL_SCLIRQ_QUERY_PROC_FENCE = 16,
    E_HAL_SCLIRQ_QUERY_IRQ_TOP_NUM = 17,
} HalSclIrqQueryType_e;

typedef enum
{
    E_HAL_SCL_CTX_CMDBUF_OPR = 0,
    E_HAL_SCL_CTX_CMDBUF_NUM = 1,
} HalSclCtxCMDBufType_e;

typedef enum
{
    E_HAL_SCL_IRQ_SCL = 0,
    E_HAL_SCL_IRQ_RT = 0,
    E_HAL_SCL_IRQ_M2M = 1,
    E_HAL_SCL_IRQ_TYPE = 1,
} HalSclIrqEnableType_e;

typedef struct
{
    short unsigned int u16X;
    short unsigned int u16Y;
    short unsigned int u16Width;
    short unsigned int u16Height;
} HalSclWindowConfig_t;

typedef struct
{
    unsigned char bCropEn;
    HalSclWindowConfig_t stCropWin;
} HalVpeSclCropConfig_t;

typedef struct
{
    HalVpeDmaPort_e enPortId;
    unsigned char bJpeHkEn;
    unsigned char bEmi;
    unsigned char bRingEn;
    short unsigned int u16FrameIdx;
    short unsigned int u16RingBufStartLine;
    short unsigned int u16RingBufHeight;
    long long unsigned int u64PhyEndAddr[3];
    long long unsigned int u64PhyRingStartAddr[3];
} HalSclDmaOutputJpeHandShakeConfig_t;

typedef struct
{
    HalVpeDmaPort_e enPortId;
    unsigned char bHkRing;
    unsigned char bHkDual;
    short unsigned int u16FrameIdx;
    short unsigned int u16RingBufStartLine;
    short unsigned int u16RingBufHeight;
    long long unsigned int u64PhyEndAddr[3];
    long long unsigned int u64PhyRingStartAddr[3];
} HalSclDmaOutputVencHandShakeCofig_t;

typedef struct
{
    long long unsigned int u64PhyAddr[3];
    long unsigned int u32Stride[3];
    HalSclDmaOutputJpeHandShakeConfig_t stJpeHkInfo;
    HalSclDmaOutputVencHandShakeCofig_t stVencHkInfo;
} HalSclDmaOutputBufferConfig_t;

typedef struct
{
    HalSclDmaOutputBufferConfig_t stDmaBufCfg[3];
    HalVpeSclCropConfig_t stCropCfg;
    HalVpeSclCropConfig_t stPreCropCfg[3];
    HalSclWindowConfig_t stPortSizeCfg[3];
    HalSclWindowConfig_t stInputCfg;
    HalSclDmaColorType_e enInputFormat;
    HalPixelCompressMode_e enInputCompress;
    HalSclDmaColorType_e enPortFormat[3];
    unsigned char bUserSetPortSize[3];
    unsigned char bEn[3];
    HalVpeSclRotationType_e enRot[3];
    unsigned char bMirror[3];
    unsigned char bFlip[3];
    HalVpeWDMAType_e enWdmaType[3];
    HalPixelCompressMode_e enCompress[3];
    short unsigned int u16MatchLine[3];
    short unsigned int u16FenceId;
    unsigned char bCheckSizeRation;
} MHalSclCtxConfig_t;

typedef struct
{
    HalSclDmaOutputBufferConfig_t stDmaBufCfg;
    HalVpeSclCropConfig_t stPreCropCfg;
    HalVpeSclCropConfig_t stPostCropCfg;
    HalSclWindowConfig_t stSrcSizeCfg;
    HalSclWindowConfig_t stHvspOutputSizeCfg;
    HalSclDmaColorType_e enPortFormat;
    HalVpeWDMAType_e enWdmaType;
    HalSclIpMuxType_e enPortIPMux;
    HalSclOutputMode_e enOutBind;
    HalVpeDmaPort_e enInBind;
    HalPixelCompressMode_e enCompress;
    HalVpeSclRotationType_e enRot;
    unsigned char u8HvspTbl;
    unsigned char bMirror;
    unsigned char bFlip;
    unsigned char bDmaEn;
    unsigned char bLineOffset;
    unsigned char bBind;
} HalSclHwPortConfig_t;

typedef struct
{
    long unsigned int u32PortProcessCount[3];
    long unsigned int u32PortProcessTotalCount[3];
    long long unsigned int u64FPSTimestamp[3];
    long unsigned int u32PortFps[3];
    long unsigned int u32ProcessCount;
    long unsigned int u32ProcessFence;
} HalSclIrqScInts_t;

typedef struct
{
    HalSclHwPortConfig_t stPortCfg[3];
    HalSclIrqEnableType_e enIRQType;
    HalSclIrqScInts_t stSclInts;
} HalSclHwCtxConfig_t;

typedef struct
{
    void *CmdqHandler;
    MHalSclCtxConfig_t stCtx;
    HalVpeSclInstance_e eInst;
    HalVpeTopInputMode_e enTopIn;
    HalSclInputPortMode_e eInMode;
    HalSclOutputMode_e eOutMode;
} MhalSclHandleConfig_t;

typedef struct
{
    void *pvValueIdxTbl;
    void *pvInquireTbl;
    void *pvSramTbl[1];
    void *pvMloadHandler;
    void *pvSclMhalCtx;
    void *pvSclHalHwCtx;
    long unsigned int u32TblCnt;
    long unsigned int u32SramTblCnt[1];
} HalSclHandlerConfig_t;

typedef struct
{
    HalSclQueryFunction_e enQF;
    HalVpeDmaPort_e enPortId;
    HalVpeDmaPort_e enCfgPortId;
    void *pCfg;
    long unsigned int u32CfgSize;
} HalQueryInputConfig_t;

typedef struct
{
    HalSclQueryRet_e enQueryRet;
    void (*pfForSet)(void *, void *);
    void *pPatch;
    void (*pfForPatch)(void *, void *);
} HalQueryOutputConfig_t;

typedef struct
{
    HalQueryInputConfig_t stInQ;
    HalQueryOutputConfig_t stOutQ;
} HalQueryFuncConfig_t;

typedef struct
{
    HalSclIrqQueryType_e enType;
    HalSclIrqEnableType_e enIsrType;
    HalVpeDmaPort_e enPortId;
    long long unsigned int u64QueryAns;
} HalQueryIrqConfig_t;

typedef struct
{
    HalSclIrqExecType_e enType;
    HalSclIrqEnableType_e enIsrType;
    HalVpeDmaPort_e enPortId;
    long long unsigned int u64Time;
} HalExecIrqConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    HalVpeSclRotationType_e enRot;
    unsigned char bMirror;
    unsigned char bFlip;
    unsigned char bBind;
} HalSetImageConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    HalSclDmaColorType_e enPortFormat;
    HalVpeWDMAType_e enWdmaType;
    HalPixelCompressMode_e enCompress;
    short unsigned int u16MatchLine;
    unsigned char bDmaEn;
    unsigned char bBind;
} HalSetDmaConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    HalVpeSclCropConfig_t stPreCropCfg;
    HalVpeSclCropConfig_t stPostCropCfg;
    HalSclWindowConfig_t stSrcSizeCfg;
    HalSclWindowConfig_t stHvspOutputSizeCfg;
    HalSclOutputMode_e enOutBind;
    HalVpeDmaPort_e enInBind;
    HalSclIpMuxType_e enPortIPMux;
    HalSclDmaColorType_e enPortFormat;
    long unsigned int u32HspRatio;
    long unsigned int u32VspRatio;
    unsigned char bBind;
    unsigned char bCheckSizeRation;
} HalSetSizeConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    HalSclWindowConfig_t stSrcSizeCfg;
    HalSclDmaColorType_e enPortFormat;
    HalVpeDmaPort_e enInBind;
    HalSclIpMuxType_e enPortIPMux;
    HalPixelCompressMode_e enCompress;
    unsigned char bBind;
} HalSetInputConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    HalSclDmaOutputBufferConfig_t stDmaBufCfg;
    HalVpeWDMAType_e enWdmaType;
    HalSclWindowConfig_t stOutputSizeCfg;
    unsigned char bLineOffset;
    unsigned char bMirror;
    unsigned char bSet;
    unsigned char bFlip;
    unsigned char bBind;
} HalSetProcessConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    unsigned char bTrigEn[3];
} HalSetRegFilpConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    unsigned char bbind[3];
} HalSetCheckDmaSignalConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    long unsigned int u32QpHistogram;
} HalSetQpHistogramConfig_t;

extern unsigned char gbPtgen;

extern HalSclIrqEnableMode_e _geIrqEnableMode[1];

#endif
