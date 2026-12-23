#ifndef _CHIP_COMMON_VPE_HAL_MERCURY6_SCL_INC_HAL_SCL_ST_H_
#define _CHIP_COMMON_VPE_HAL_MERCURY6_SCL_INC_HAL_SCL_ST_H_

#include "../../../common/inc/hal_scl_enum.h"

typedef enum
{
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V = 0,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_V = 1,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_V = 2,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP3_V = 3,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP4_V = 4,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP5_V = 5,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H = 6,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP1_H = 7,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP2_H = 8,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP3_H = 9,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP4_H = 10,
    E_HAL_SCL_HVSP_SRAM_DUMP_HVSP5_H = 11,
    E_HAL_SCL_HVSP_SRAM_DUMP_NUM = 12,
} HalSclHvspSramDumpType_e;

typedef enum
{
    E_HAL_SCL_FUNC_RESET = 0,
    E_HAL_SCL_FUNC_JPE2SC_RDY = 1,
    E_HAL_SCL_FUNC_VEN2SC_RDY = 2,
    E_HAL_SCL_FUNC_FORCE_ISP_ACK = 3,
    E_HAL_SCL_FUNC_FORCE_VIF_ACK = 4,
    E_HAL_SCL_FUNC_CROP_STATUS_FRAMESYNC = 5,
    E_HAL_SCL_FUNC_DDA_EN = 6,
    E_HAL_SCL_FUNC_DDA_HTH_MULT = 7,
    E_HAL_SCL_FUNC_DDA_HTH_DIV = 8,
    E_HAL_SCL_FUNC_DDA_VTH_MULT = 9,
    E_HAL_SCL_FUNC_DDA_VTH_DIV = 10,
    E_HAL_SCL_FUNC_DMA_REQ = 11,
    E_HAL_SCL_FUNC_DMA_TH = 12,
    E_HAL_SCL_FUNC_HVSP_SC_DOWN_EN = 13,
    E_HAL_SCL_FUNC_NUM = 14,
} HalSclFuncType_e;

typedef enum
{
    E_HAL_VPE_SCL_MAIN = 0,
    E_HAL_VPE_SCL_SUB = 1,
    E_HAL_VPE_SCL_INST_NUM = 2,
} HalVpeSclInstance_e;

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
    E_HAL_SCL_OUTPUT_PORT0 = 0,
    E_HAL_SCL_OUTPUT_PORT1 = 1,
    E_HAL_SCL_OUTPUT_PORT2 = 2,
    E_HAL_SCL_OUTPUT_PORT3 = 3,
    E_HAL_SCL_OUTPUT_PORT4 = 4,
    E_HAL_SCL_OUTPUT_PORT5 = 5,
    E_HAL_SCL_INPUT_PORT = 6,
    E_HAL_SCL_OUTPUT_PORT_NUM = 6,
    E_HAL_ROT_OUTPUT_PORT = 7,
    E_HAL_DMA_PORT_MAX = 8,
    E_HAL_SCL_OUTPUT_PORT6 = 8,
    E_HAL_SCL_OUTPUT_PORT7 = 8,
    E_HAL_SCL_OUTPUT_PORT8 = 8,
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
    E_HAL_SCL_IP_MUX_ISP = 0,
    E_HAL_SCL_IP_MUX_HVSP = 1,
    E_HAL_SCL_IP_MUX_PAT_TGEN = 2,
    E_HAL_SCL_IP_MUX_RDMA = 3,
    E_HAL_SCL_IP_MUX_DIP = 4,
    E_HAL_SCL_IP_MUX_VIF = 5,
    E_HAL_SCL_IP_MUX_PAT_TGEN_YUV = 6,
    E_HAL_SCL_IP_MUX_ROT = 7,
    E_HAL_SCL_IP_MUX_MAX = 8,
} HalSclIpMuxType_e;

typedef enum
{
    E_HAL_SCLIRQ_QUERY_VSYNC = 0,
    E_HAL_SCLIRQ_QUERY_DONE = 1,
    E_HAL_SCLIRQ_QUERY_VENCFRMST = 2,
    E_HAL_SCLIRQ_QUERY_MATCHLINE_0 = 3,
    E_HAL_SCLIRQ_QUERY_MATCHLINE_1 = 4,
    E_HAL_SCLIRQ_QUERY_MATCHLINE_2 = 5,
    E_HAL_SCLIRQ_QUERY_OTHERS = 6,
    E_HAL_SCLIRQ_QUERY_IRQNUMMAX = 7,
    E_HAL_SCLIRQ_QUERY_ISPEND = 8,
    E_HAL_SCLIRQ_QUERY_AFF = 9,
    E_HAL_SCLIRQ_QUERY_PORT_ACT = 10,
    E_HAL_SCLIRQ_QUERY_PORT_DONE = 11,
    E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_Y = 12,
    E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_C = 13,
    E_HAL_SCLIRQ_QUERY_PORT_ACTBUF_V = 14,
    E_HAL_SCLIRQ_QUERY_WAIT_FENCE = 15,
    E_HAL_SCLIRQ_QUERY_PROC_FENCE = 16,
} HalSclIrqQueryType_e;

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
    E_HAL_SCL_CTX_CMDBUF_OPR = 0,
    E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_UP_0_V = 1,
    E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_UP_1_V = 2,
    E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_DOWN_0_V = 3,
    E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_DOWN_1_V = 4,
    E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_UP_0_H = 5,
    E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_UP_1_H = 6,
    E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_DOWN_0_H = 7,
    E_HAL_SCL_CTX_CMDBUF_HVSPSRAM_DOWN_1_H = 8,
    E_HAL_SCL_CTX_CMDBUF_NUM = 9,
} HalSclCtxCMDBufType_e;

typedef enum
{
    E_HAL_SCL_CMDQ_FORCE_CLOSE = 0,
    E_HAL_SCL_CMDQ_FORCE_OPEN = 1,
    E_HAL_SCL_CMDQ_FORCE_TOGGLE = 2,
    E_HAL_SCL_CMDQ_FORCE_TYPE = 3,
} HalSclCmdqForceType_e;

typedef struct
{
    HalSclFilter_e enType;
    void *pvCfg;
} HalSclFilterConfig_t;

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
    unsigned char bJpeHkEn;
    unsigned char bEmi;
    unsigned char bRingEn;
    short unsigned int u16RingBufHeight;
} HalSclDmaOutputJpdHandShakeConfig_t;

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
    unsigned int u32Stride[3];
    HalSclDmaOutputJpeHandShakeConfig_t stJpeHkInfo;
    HalSclDmaOutputJpdHandShakeConfig_t stJpdHkInfo;
    HalSclDmaOutputVencHandShakeCofig_t stVencHkInfo;
} HalSclDmaOutputBufferConfig_t;

typedef struct
{
    HalSclDmaOutputBufferConfig_t stDmaBufCfg[8];
    HalVpeSclCropConfig_t stCropCfg;
    HalVpeSclCropConfig_t stPreCropCfg[8];
    HalSclWindowConfig_t stPortSizeCfg[8];
    HalSclWindowConfig_t stInputCfg;
    HalSclFilterConfig_t stFilterCfg[8];
    HalSclDmaColorType_e enInputFormat;
    HalPixelCompressMode_e enInputCompress;
    HalSclDmaColorType_e enPortFormat[8];
    HalSclPatGenType_e enPatType;
    unsigned char bUserSetPortSize[8];
    unsigned char bEn[8];
    HalVpeSclRotationType_e enRot[8];
    unsigned char bMirror[8];
    unsigned char bFlip[8];
    HalVpeWDMAType_e enWdmaType[8];
    HalPixelCompressMode_e enCompress[8];
    short unsigned int u16MatchLine[8];
    short unsigned int u16FenceId;
    unsigned char bCheckSizeRation;
    unsigned char bTotalReset;
} MHalSclCtxConfig_t;

typedef struct
{
    HalSclDmaOutputBufferConfig_t stDmaBufCfg;
    HalVpeSclCropConfig_t stPreCropCfg;
    HalVpeSclCropConfig_t stPostCropCfg;
    HalSclWindowConfig_t stSrcSizeCfg;
    HalSclWindowConfig_t stDdaOutputSizeCfg;
    HalSclWindowConfig_t stHvspOutputSizeCfg;
    HalSclFilterConfig_t stFilterCfg;
    HalSclDmaColorType_e enPortFormat;
    HalVpeWDMAType_e enWdmaType;
    HalSclIpMuxType_e enPortIPMux;
    HalVpeDmaPort_e enInBind;
    HalPixelCompressMode_e enCompress;
    HalVpeSclRotationType_e enRot;
    unsigned char u8HspTbl;
    unsigned char u8VspTbl;
    unsigned char bMirror;
    unsigned char bFlip;
    unsigned char bDmaEn;
    unsigned char bLineOffset;
    unsigned char bBind;
    unsigned char bFormatChange;
} HalSclHwPortConfig_t;

typedef struct
{
    unsigned int u32PortProcessCount[8];
    unsigned int u32PortProcessTotalCount[8];
    long long unsigned int u64FPSTimestamp[8];
    unsigned int u32PortFps[8];
    unsigned int u32ProcessCount;
    unsigned int u32ProcessFence;
    unsigned int u32ResetCount;
} HalSclIrqScInts_t;

typedef struct
{
    HalSclHwPortConfig_t stPortCfg[8];
    HalSclIrqEnableType_e enIRQType;
    HalSclIrqScInts_t stSclInts;
} HalSclHwCtxConfig_t;

typedef struct
{
    void *CmdqHandler;
    MHalSclCtxConfig_t stCtx;
    HalVpeSclInstance_e eInst;
    HalSclInputPortMode_e eInMode;
    HalSclInputDevice_e eInDev;
    unsigned int eOutMode;
} MhalSclHandleConfig_t;

typedef struct
{
    void *pvInquireTbl;
    void *pvSramTbl[9];
    void *pvSclMhalCtx;
    void *pvSclHalHwCtx;
    unsigned int u32TblCnt;
    unsigned int u32SramTblCnt[9];
} HalSclHandlerConfig_t;

typedef struct
{
    HalSclQueryFunction_e enQF;
    HalVpeDmaPort_e enPortId;
    HalVpeDmaPort_e enCfgPortId;
    void *pCfg;
    unsigned int u32CfgSize;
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
    HalSclWindowConfig_t stDdaOutputSizeCfg;
    HalSclWindowConfig_t stHvspOutputSizeCfg;
    HalSclFilterConfig_t stFilterCfg;
    HalVpeDmaPort_e enInBind;
    HalSclIpMuxType_e enPortIPMux;
    HalSclDmaColorType_e enPortFormat;
    unsigned int u32HspRatio;
    unsigned int u32VspRatio;
    unsigned int u32DdaHspRatio;
    unsigned int u32DdaVspRatio;
    unsigned char bBind;
    unsigned char bCheckSizeRation;
    unsigned char bUseHLpf;
    unsigned char bUseVLpf;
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
    HalSclPatGenType_e enPatType;
    unsigned char bBind;
} HalSetInputConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    HalSclDmaOutputBufferConfig_t stDmaBufCfg;
    HalVpeWDMAType_e enWdmaType;
    HalSclWindowConfig_t stOutputSizeCfg;
    HalSclDmaColorType_e enPortFormat;
    unsigned char bLineOffset;
    unsigned char bMirror;
    unsigned char bSet;
    unsigned char bFlip;
    unsigned char bBind;
    unsigned int u32Area;
    unsigned char bBindJpeFail;
    unsigned char bBindJpdFail;
    unsigned char bBindVenFail;
    HalVpeSclCropConfig_t stPreCropCfg;
    HalSclWindowConfig_t stSrcSizeCfg;
} HalSetProcessConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    void *CmdqHandler;
    unsigned char bTrigEn[8];
} HalSetRegFilpConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    unsigned int u32QpHistogram;
} HalSetQpHistogramConfig_t;

typedef struct
{
    HalQueryInputConfig_t *pstInQ;
    unsigned char bTotalReset;
    HalSclInputPortMode_e enInputMode;
} HalSetSwResetConfig_t;

extern unsigned char gbPtgen;

extern HalSclIrqEnableMode_e _geIrqEnableMode[5];

#endif
