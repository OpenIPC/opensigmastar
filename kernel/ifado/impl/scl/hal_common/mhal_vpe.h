#ifndef _MHAL_VPE_H_
#define _MHAL_VPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

typedef struct
{
    MI_U64 u64TblAddr[3];
} MHalVpeSclMapConfig_t;

struct MHAL_VPE_HalVideoBuffer_s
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
};

typedef struct MHAL_VPE_HalVideoBuffer_s MHalVideoBufferInfo_t;

typedef enum
{
    E_MHAL_SCL_MESSAGE_VENC_FRAMECNT = 0,
    E_MHAL_SCL_MESSAGE_TYPE = 1,
} MHalVpeSclMessageType_e;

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
} MHalVpeDmaPort_e;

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
    E_MHAL_SCL_INPUT_MODE_NUM = 7,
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
} MHalVpeIrqStatus_e;

typedef enum
{
    E_MHAL_SCL_IRQ_REALTIME_MODE = 1,
    E_MHAL_SCL_IRQ_FRAME_MODE = 2,
    E_MHAL_SCL_IRQ_ONLYDONEINT_MODE = 16,
    E_MHAL_SCL_IRQ_MULTIINT_MODE = 32,
} MHalVpeIrqEnableMode_e;

typedef enum
{
    E_MHAL_VPE_WDMA_TYPE_NORMAL = 0,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL = 1,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING = 2,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI = 3,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI = 4,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI = 5,
    E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY = 6,
    E_MHAL_VPE_WDMA_TYPE_MAP_INPLACE = 7,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING = 8,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC = 9,
    E_MHAL_VPE_WDMA_TYPE = 10,
} MHalVpeWDMAType_e;

typedef enum
{
    E_MHAL_VPE_SCL_FILTER_AUTO = 0,
    E_MHAL_VPE_SCL_FILTER_BILINEAR = 1,
    E_MHAL_VPE_SCL_FILTER_BICUBIC = 2,
    E_MHAL_VPE_SCL_FILTER_SELFDEFINED = 3,
    E_MHAL_VPE_SCL_FILTER_TYPE = 4,
} MHalVpeSclFilter_e;

typedef enum
{
    E_MHAL_VPE_SCL_CRC_NONE = 0,
    E_MHAL_VPE_SCL_CRC_FRM_LAST = 1,
    E_MHAL_VPE_SCL_CRC_AFTER_FRM = 2,
    E_MHAL_VPE_SCL_CRC_READ_ONLY = 3,
} MHalVpeSclCrcMode_e;

typedef enum
{
    E_MHAL_SCL_PATGEN_TYPE_STATIC = 0,
    E_MHAL_SCL_PATGEN_TYPE_DYNAMIC = 1,
    E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN = 2,
    E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN = 3,
    E_MHAL_SCL_PATGEN_TYPE_TOGGLE_TIMEGEN = 4,
    E_MHAL_SCL_PATGEN_TYPE = 5,
} MHalVpeSclPatgenType_t;

typedef struct
{
    void *pCtx;
    MHalVpeIrqEnableMode_e enIrqMode;
    MHalSclInputPortMode_e enInputMode;
    MHalSclInputDevice_e enInputDevNum;
    MHalSclOutputMode_e enOutputPort;
    MHalSclOutputMode_e enMatchlinePort;
    MI_BOOL u8En;
} MHalVpeSclIrq_t;

typedef struct
{
    MHalVideoBufferInfo_t stBufferInfo;
    MI_BOOL bEn;
} MHalVpeSclOutputPortBufferConfig_t;

typedef struct
{
    MHalVpeSclOutputPortBufferConfig_t stCfg[11];
} MHalVpeSclOutputBufferConfig_t;

typedef struct
{
    MI_BOOL bEnable;
    MHalVpeSclPatgenType_t eType;
    MI_SYS_WindowSize_t stSize;
} MHalVpeSclPatgenConfig_t;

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
} MHalVpeDdaHvspConfig_t;

#endif
