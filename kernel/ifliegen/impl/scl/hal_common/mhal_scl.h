#ifndef _MHAL_SCL_H_
#define _MHAL_SCL_H_

typedef struct MHAL_SCL_HalVideoBuffer_s MHalVideoBufferInfo_t;
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

typedef enum
{
    E_MHAL_SCL_HVSP_COLOR_Y = 0,
    E_MHAL_SCL_HVSP_COLOR_C = 1,
    E_MHAL_SCL_HVSP_COLOR_MAX = 2,
} MHALSclHvspColorType_e;

typedef enum
{
    E_MHAL_SCL_HVSP_SRAM_DUMP_0_V = 0,
    E_MHAL_SCL_HVSP_SRAM_DUMP_1_V = 1,
    E_MHAL_SCL_HVSP_SRAM_DUMP_2_V = 2,
    E_MHAL_SCL_HVSP_SRAM_DUMP_3_V = 3,
    E_MHAL_SCL_HVSP_SRAM_DUMP_4_V = 4,
    E_MHAL_SCL_HVSP_SRAM_DUMP_5_V = 5,
    E_MHAL_SCL_HVSP_SRAM_DUMP_6_V = 6,
    E_MHAL_SCL_HVSP_SRAM_DUMP_7_V = 7,
    E_MHAL_SCL_HVSP_SRAM_DUMP_8_V = 8,
    E_MHAL_SCL_HVSP_SRAM_DUMP_0_H = 9,
    E_MHAL_SCL_HVSP_SRAM_DUMP_1_H = 10,
    E_MHAL_SCL_HVSP_SRAM_DUMP_2_H = 11,
    E_MHAL_SCL_HVSP_SRAM_DUMP_3_H = 12,
    E_MHAL_SCL_HVSP_SRAM_DUMP_4_H = 13,
    E_MHAL_SCL_HVSP_SRAM_DUMP_5_H = 14,
    E_MHAL_SCL_HVSP_SRAM_DUMP_6_H = 15,
    E_MHAL_SCL_HVSP_SRAM_DUMP_7_H = 16,
    E_MHAL_SCL_HVSP_SRAM_DUMP_8_H = 17,
    E_MHAL_SCL_HVSP_SRAM_DUMP_MAX = 18,
} MHALSclHvspSramDumpType_e;

typedef enum
{
    E_MI_SCL_SRC_FROM_INVALID = 0,
    E_MI_SCL_SRC_FROM_ISP_REALTIME = 1,
    E_MI_SCL_SRC_FROM_RDMA0 = 2,
    E_MI_SCL_SRC_FROM_YUV_REALTIME = 3,
    E_MI_SCL_SRC_FROM_RDMA1 = 4,
    E_MI_SCL_SRC_FROM_RDMA_ROT = 5,
    E_MI_SCL_SRC_FROM_RDMA_MAP = 6,
    E_MI_SCL_SRC_FROM_ISP_REALTIME1 = 7,
    E_MI_SCL_SRC_FROM_RDMA2 = 8,
    E_MI_SCL_SRC_FROM_YUV_REALTIME1 = 9,
    E_MI_SCL_SRC_FROM_HVP_REALTIME0 = 10,
    E_MI_SCL_SRC_FROM_VDEC = 11,
    E_MI_SCL_SRC_FROM_MAX = 12,
} MI_SCL_IMPL_SourceSelect_e;

typedef enum
{
    E_MI_SCL_IMPL_CLKTYPE_FCLK1 = 0,
    E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF = 1,
    E_MI_SCL_IMPL_CLKTYPE_DIP = 2,
    E_MI_SCL_IMPL_CLKTYPE_MAX_NUM = 3,
} MI_SCL_IMPL_ClkType_e;

typedef struct
{
    MI_U64 u64TblAddr[3];
} MHalSclMapConfig_t;

typedef struct
{
    MI_U16 u16X;
    MI_U16 u16Y;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MHalSclCropWindowConfig_t;

struct MHAL_SCL_HalVideoBuffer_s
{
    MI_U64 u64PhyAddr[3];
    MI_U32 u32StartMirrorAddrShift[3];
    MI_U32 u32Stride[3];
    MI_U64 u64PhyEndAddr[3];
    MI_U64 u64PhyRingStartAddr[3];
    MI_U16 u16RingBufHeight;
    MI_U16 u16FrameIdx;
    MI_U16 u16RingBufStartLine;
    MI_U64 u64HeaderBaseAddr[3];
    MI_U64 u64HeaderSize[3];
    MI_U16 u16ChnIdx;
    MI_U16 u16TaskFence;
    MI_U16 u16GlobalIdx;
};

typedef struct MHAL_SCL_HalVideoBuffer_s MHalVideoBufferInfo_t;

typedef enum
{
    E_MHAL_SCL_MESSAGE_VENC_FRAMECNT = 0,
    E_MHAL_SCL_MESSAGE_TYPE = 1,
} MHalSclMessageType_e;

typedef enum
{
    E_MHAL_SCL_OUTPUT_PORT0 = 0,
    E_MHAL_SCL_OUTPUT_PORT1 = 1,
    E_MHAL_SCL_OUTPUT_PORT2 = 2,
    E_MHAL_SCL_OUTPUT_PORT3 = 3,
    E_MHAL_SCL_OUTPUT_PORT4 = 4,
    E_MHAL_SCL_OUTPUT_PORT5 = 5,
    E_MHAL_SCL_OUTPUT_PORT6 = 6,
    E_MHAL_SCL_OUTPUT_PORT7 = 7,
    E_MHAL_SCL_OUTPUT_PORT8 = 8,
    E_MHAL_SCL_OUTPUT_PORTROT = 9,
    E_MHAL_SCL_INPUT_PORT = 10,
    E_MHAL_SCL_PORT_MAX = 11,
} MHalSclDmaPort_e;

typedef enum
{
    E_MHAL_SCL_OUTPUT_MODE_INVALID = 0,
    E_MHAL_SCL_OUTPUT_MODE_PORT0 = 1,
    E_MHAL_SCL_OUTPUT_MODE_PORT1 = 2,
    E_MHAL_SCL_OUTPUT_MODE_PORT2 = 4,
    E_MHAL_SCL_OUTPUT_MODE_PORT3 = 8,
    E_MHAL_SCL_OUTPUT_MODE_PORT4 = 16,
    E_MHAL_SCL_OUTPUT_MODE_PORT5 = 32,
    E_MHAL_SCL_OUTPUT_MODE_PORT6 = 64,
    E_MHAL_SCL_OUTPUT_MODE_PORT7 = 128,
    E_MHAL_SCL_OUTPUT_MODE_PORT8 = 256,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE = 65536,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE = 131072,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_3LEVEL_MODE = 262144,
} MHalSclOutputMode_e;

typedef enum
{
    E_MHAL_SCL_INPUT_MODE_ISP = 0,
    E_MHAL_SCL_INPUT_MODE_RDMA = 1,
    E_MHAL_SCL_INPUT_MODE_VIF = 2,
    E_MHAL_SCL_INPUT_MODE_ROT = 3,
    E_MHAL_SCL_INPUT_MODE_MAP = 4,
    E_MHAL_SCL_INPUT_MODE_PAT = 5,
    E_MHAL_SCL_INPUT_MODE_HVP = 6,
    E_MHAL_SCL_INPUT_MODE_VDEC = 7,
    E_MHAL_SCL_INPUT_MODE_NUM = 8,
} MHalSclInputPortMode_e;

typedef enum
{
    E_MHAL_SCL_INPUT_DEVICE_0 = 0,
    E_MHAL_SCL_INPUT_DEVICE_1 = 1,
    E_MHAL_SCL_INPUT_DEVICE_2 = 2,
    E_MHAL_SCL_INPUT_DEVICE_3 = 3,
    E_MHAL_SCL_INPUT_DEVICE_4 = 4,
    E_MHAL_SCL_INPUT_DEVICE_5 = 5,
    E_MHAL_SCL_INPUT_DEVICE_6 = 6,
    E_MHAL_SCL_INPUT_DEVICE_7 = 7,
    E_MHAL_SCL_INPUT_DEVICE_MAX = 8,
} MHalSclInputDevice_e;

typedef enum
{
    E_MHAL_SCL_ENC_DEVICE_0 = 0,
    E_MHAL_SCL_ENC_DEVICE_1 = 1,
    E_MHAL_SCL_ENC_DEVICE_2 = 2,
    E_MHAL_SCL_ENC_DEVICE_3 = 3,
    E_MHAL_SCL_ENC_DEVICE_MAX = 4,
} MHalSclEncDevice_e;

typedef enum
{
    E_MHAL_SCL_IRQ_NONE = 0,
    E_MHAL_SCL_IRQ_VSYNC = 1,
    E_MHAL_SCL_IRQ_FRAMEDONE = 2,
    E_MHAL_SCL_IRQ_FRAMEDROP = 4,
    E_MHAL_SCL_IRQ_VENCFRMST = 8,
    E_MHAL_SCL_IRQ_CRC_FAIL = 16,
    E_MHAL_SCL_IRQ_MATCHLINE_0 = 32,
    E_MHAL_SCL_IRQ_MATCHLINE_1 = 64,
    E_MHAL_SCL_IRQ_MATCHLINE_2 = 128,
    E_MHAL_SCL_IRQ_MATCHLINE_3 = 256,
    E_MHAL_SCL_IRQ_MATCHLINE_4 = 512,
    E_MHAL_SCL_IRQ_MATCHLINE_5 = 1024,
    E_MHAL_SCL_IRQ_MATCHLINE_6 = 2048,
    E_MHAL_SCL_IRQ_MATCHLINE_7 = 4096,
    E_MHAL_SCL_IRQ_MATCHLINE_8 = 8192,
    E_MHAL_SCL_IRQ_DOUBLE_VSYNC = 65536,
} MHalSclIrqStatus_e;

typedef enum
{
    E_MHAL_SCL_IRQ_REALTIME_MODE = 1,
    E_MHAL_SCL_IRQ_FRAME_MODE = 2,
    E_MHAL_SCL_IRQ_ONLYDONEINT_MODE = 16,
    E_MHAL_SCL_IRQ_MULTIINT_MODE = 32,
} MHalSclIrqEnableMode_e;

typedef enum
{
    E_MHAL_SCL_WDMA_TYPE_NORMAL = 0,
    E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_DUAL = 1,
    E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_RING = 2,
    E_MHAL_SCL_WDMA_TYPE_LOW_LATENCY = 3,
    E_MHAL_SCL_WDMA_TYPE_MAP_INPLACE = 4,
    E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING = 5,
    E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC = 6,
    E_MHAL_SCL_WDMA_TYPE_NO_HANDSHAKE_HW_AUTOSYNC = 7,
    E_MHAL_SCL_WDMA_TYPE_DISP = 8,
    E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI = 9,
    E_MHAL_SCL_WDMA_TYPE = 10,
} MHalSclWDMAType_e;

typedef enum
{
    E_MHAL_SCL_FILTER_AUTO = 0,
    E_MHAL_SCL_FILTER_BILINEAR = 1,
    E_MHAL_SCL_FILTER_BICUBIC = 2,
    E_MHAL_SCL_FILTER_SELFDEFINED = 3,
    E_MHAL_SCL_FILTER_TYPE = 4,
} MHalSclFilter_e;

typedef enum
{
    E_MHAL_SCL_CRC_NONE = 0,
    E_MHAL_SCL_CRC_FRM_LAST = 1,
    E_MHAL_SCL_CRC_AFTER_FRM = 2,
    E_MHAL_SCL_CRC_READ_ONLY = 3,
} MHalSclCrcMode_e;

typedef enum
{
    E_MHAL_SCL_PATGEN_TYPE_STATIC = 0,
    E_MHAL_SCL_PATGEN_TYPE_DYNAMIC = 1,
    E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN = 2,
    E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN = 3,
    E_MHAL_SCL_PATGEN_TYPE = 4,
} MHalSclPatgenType_t;

typedef enum
{
    E_MHAL_SCL_GOP_DOCTOR_MAX_CNT = 0,
    E_MHAL_SCL_GOP_DOCTOR_CUR_CNT = 1,
} MHalGopDoctorMode_e;

typedef struct
{
    void *pCtx;
    MHalSclIrqEnableMode_e enIrqMode;
    MHalSclInputPortMode_e enInputMode;
    MHalSclInputDevice_e enInputDevNum;
    MHalSclOutputMode_e enOutputPort;
    MHalSclOutputMode_e enMatchlinePort;
    MI_BOOL u8En;
} MHalSclIrq_t;

typedef struct
{
    MHalVideoBufferInfo_t stBufferInfo;
    MI_BOOL bEn;
} MHalSclOutputPortBufferConfig_t;

typedef struct
{
    MHalSclOutputPortBufferConfig_t stCfg[11];
} MHalSclOutputBufferConfig_t;

typedef struct
{
    MI_BOOL bEnable;
    MHalSclPatgenType_t eType;
    MI_SYS_WindowSize_t stSize;
} MHalSclPatgenConfig_t;

typedef struct
{
    MI_U16 u16DdaInW;
    MI_U16 u16DdaInH;
    MI_U16 u16DdaOutW;
    MI_U16 u16DdaOutH;
    MI_BOOL bHvspHEn;
    MI_U32 u32HvspHRatio;
    MI_BOOL bHvspVEn;
    MI_U32 u32HvspVRatio;
    MI_BOOL bHvspHFixedTblEn;
    MI_U8 u8HvspHFixedTblId;
    MI_BOOL bHvspVFixedTblEn;
    MI_U8 u8HvspVFixedTblId;
    MI_BOOL bHvspHBicubicEn;
    MI_BOOL bHvspVBicubicEn;
    MI_BOOL bLineBufMd;
    MI_BOOL bDdaLineBufMd;
    MI_BOOL bHvspBypassEn;
    MI_BOOL bVspBypassEn;
    MI_BOOL bFTblEn;
    MI_U8 u8TblId;
} MHalSclDdaHvspConfig_t;

typedef struct
{
    MI_BOOL bEn;
    MI_U16 u16SCLHvspInW;
    MI_U16 u16SCLHvspInH;
    MI_U16 u16SCLHvspOutW;
    MI_U16 u16SCLHvspOutH;
    MI_BOOL bSCLHspEn;
    MI_BOOL bSCLVspEn;
    MI_U32 u32SCLHvspHRatio;
    MI_U32 u32SCLHvspVRatio;
    MI_U16 u16DIPHvspInW;
    MI_U16 u16DIPHvspInH;
    MI_U16 u16DIPHvspOutW;
    MI_U16 u16DIPHvspOutH;
    MI_BOOL bDIPHspEn;
    MI_BOOL bDIPVspEn;
    MI_U32 u32DIPHvspHRatio;
    MI_U32 u32DIPHvspVRatio;
} MHalScl2LVScalingDownConfig_t;

#endif
