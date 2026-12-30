#ifndef _INCLUDE_VPE_MHAL_VPE_H_
#define _INCLUDE_VPE_MHAL_VPE_H_

#include "../../chip_common/common/mhal_common.h"
#include "mhal_vpe_common.h"

typedef enum
{
    E_MHAL_IQ_ROISRC_BEFORE_WDR = 0,
    E_MHAL_IQ_ROISRC_AFTER_WDR = 1,
    E_MHAL_IQ_ROISRC_WDR = 2,
    E_MHAL_IQ_ROISRC_TYPE = 3,
} MHalVpeIqWdrRoiSrcType_e;

typedef enum
{
    E_MHAL_SCL_OUTPUT_PORT0 = 0,
    E_MHAL_SCL_OUTPUT_PORT1 = 1,
    E_MHAL_SCL_OUTPUT_PORT2 = 2,
    E_MHAL_SCL_OUTPUT_PORT_NUM = 3,
    E_MHAL_SCL_OUTPUT_PORT3 = 3,
    E_MHAL_M2M_INPUT_PORT = 4,
    E_MHAL_ROT_WDMA_PORT = 5,
    E_MHAL_DMA_PORT_MAX = 6,
} MHalVpeDmaPort_e;

typedef enum
{
    E_MHAL_SCL_OUTPUT_MODE_INVALID = 0,
    E_MHAL_SCL_OUTPUT_MODE_PORT0 = 1,
    E_MHAL_SCL_OUTPUT_MODE_PORT1 = 2,
    E_MHAL_SCL_OUTPUT_MODE_PORT2 = 4,
    E_MHAL_SCL_OUTPUT_MODE_PORT3 = 8,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE = 256,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE = 512,
    E_MHAL_SCL_OUTPUT_MODE_SCALING_3LEVEL_MODE = 1024,
    E_MHAL_SCL_OUTPUT_MODE_MAX = 1025,
} MHalSclOutputMode_e;

typedef enum
{
    E_MHAL_VPE_SCL_MAIN = 0,
    E_MHAL_VPE_SCL_SUB = 1,
    E_MHAL_VPE_SCL_INST_TYPE_NUM = 2,
    E_MHAL_VPE_SCL_REALTIME = 0,
    E_MHAL_VPE_SCL_FRAMEMODE = 1,
} MHhalVpeSclInstance_e;

typedef enum
{
    E_MHAL_SCL_INPUT_MODE_REAL_TIME = 0,
    E_MHAL_SCL_INPUT_MODE_RDMA = 1,
    E_MHAL_SCL_INPUT_MODE_LDC = 2,
    E_MHAL_SCL_INPUT_MODE_ROTATION = 3,
    E_MHAL_SCL_INPUT_MODE_RSC = 4,
    E_MHAL_SCL_INPUT_MODE_NUM = 5,
} MHalSclInputPortMode_e;

typedef enum
{
    E_MHAL_SCL_IRQ_NONE = 0,
    E_MHAL_SCL_IRQ_VSYNC = 1,
    E_MHAL_SCL_IRQ_FRAMEDONE = 2,
    E_MHAL_SCL_IRQ_FRAMEDROP = 4,
    E_MHAL_SCL_IRQ_VENCFRMST = 8,
    E_MHAL_SCL_IRQ_MATCHLINE_0 = 16,
    E_MHAL_SCL_IRQ_MATCHLINE_1 = 32,
    E_MHAL_SCL_IRQ_MATCHLINE_2 = 64,
    E_MHAL_SCL_IRQ_MATCHLINE_3 = 128,
} MHalVpeIrqStatus_e;

typedef enum
{
    E_MHAL_SCL_IRQ_OFF = 0,
    E_MHAL_SCL_IRQ_PORT0 = 1,
    E_MHAL_SCL_IRQ_PORT1 = 2,
    E_MHAL_SCL_IRQ_PORT2 = 4,
    E_MHAL_SCL_IRQ_PORT3 = 8,
    E_MHAL_SCL_IRQ_MATCHLINE_PORT0 = 1,
    E_MHAL_SCL_IRQ_MATCHLINE_PORT1 = 2,
    E_MHAL_SCL_IRQ_MATCHLINE_PORT2 = 4,
    E_MHAL_SCL_IRQ_MATCHLINE_PORT3 = 8,
    E_MHAL_SCL_IRQ_3PORT_MODE = 7,
    E_MHAL_SCL_IRQ_ONLYDONEINT_MODE = 16,
    E_MHAL_SCL_IRQ_MULTIINT_MODE = 32,
    E_MHAL_SCL_IRQ_FRAME_MODE = 64,
    E_MHAL_SCL_IRQ_REALTIME_MODE = 128,
    E_MHAL_SCL_IRQ_M2M_MODE = 256,
    E_MHAL_SCL_IRQ_LDC_MODE = 512,
    E_MHAL_SCL_IRQ_ROT_MODE = 1024,
    E_MHAL_SCL_IRQ_PORT_ROTWDMA = 2048,
    E_MHAL_SCL_IRQ_OFFM2M = 4096,
    E_MHAL_SCL_IRQ_OFFROT = 8192,
    E_MHAL_SCL_IRQ_PORT2_M2M = 256,
} MHalVpeIrqEnableMode_e;

typedef enum
{
    E_MHAL_VPE_WAITDONE_ERR = 0,
    E_MHAL_VPE_WAITDONE_DMAONLY = 1,
    E_MHAL_VPE_WAITDONE_MDWINONLY = 2,
    E_MHAL_VPE_WAITDONE_DMAANDMDWIN = 3,
    E_MHAL_VPE_WAITDONE_TYPE = 4,
} MHalVpeWaitDoneType_e;

typedef enum
{
    E_MHAL_VPE_WDMA_TYPE_NORMAL = 0,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL = 1,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING = 2,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI = 3,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI = 4,
    E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI = 5,
    E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY = 6,
    E_MHAL_VPE_WDMA_TYPE = 7,
} MHalVpeWDMAType_e;

typedef struct
{
    void *pCtx;
    MHalVpeIrqEnableMode_e enIrqMode;
    MHalSclOutputMode_e enOutputPort;
    MHalSclOutputMode_e enMatchlinePort;
    unsigned char u8En;
} MHalVpeSclIrq_t;

typedef struct
{
    MHalVpeDmaPort_e enOutPort;
    MS_BOOL bMirror;
    MS_BOOL bFlip;
} MHalVpeSclPortMirrorFlipConfig_t;

typedef struct
{
    MS_BOOL bNREn;
    MS_BOOL bEdgeEn;
    MS_BOOL bESEn;
    MS_BOOL bContrastEn;
    MS_BOOL bUVInvert;
} MHalVpeIqOnOff_t;

typedef struct
{
    MS_U8 u8NRC_SF_STR;
    MS_U8 u8NRC_TF_STR;
    MS_U8 u8NRY_SF_STR;
    MS_U8 u8NRY_TF_STR;
    MS_U8 u8NRY_BLEND_MOTION_TH;
    MS_U8 u8NRY_BLEND_STILL_TH;
    MS_U8 u8NRY_BLEND_MOTION_WEI;
    MS_U8 u8NRY_BLEND_OTHER_WEI;
    MS_U8 u8NRY_BLEND_STILL_WEI;
    MS_U8 u8EdgeGain[6];
    MS_U8 u8Contrast;
} MHalVpeIqConfig_t;

typedef struct
{
    MS_BOOL bEnSkip;
    MS_U16 u16RoiAccX[4];
    MS_U16 u16RoiAccY[4];
} MHalVpeIqWdrRoiConfig_t;

typedef struct
{
    MS_U32 u32Y[4];
} MHalVpeIqWdrRoiReport_t;

typedef struct
{
    MS_BOOL bEn;
    MS_U8 u8WinCount;
    MHalVpeIqWdrRoiSrcType_e enPipeSrc;
    MHalVpeIqWdrRoiConfig_t stRoiCfg[4];
} MHalVpeIqWdrRoiHist_t;

typedef struct
{
    MHalVpeDmaPort_e enPort;
    MHalVpeSclCropConfig_t stCropInfo;
} MHalVpeSclPreCropConfig_t;

typedef struct
{
    MHalVpeDmaPort_e enPort;
    MHalPixelFormat_e enFormat;
    MHalPixelCompressMode_e enCompress;
    MHalVpeWDMAType_e enWdmaType;
    MS_U16 u16MatchLine;
} MHalVpeSclDmaConfig_t;

typedef struct
{
    MHalVideoBufferInfo_t stBufferInfo;
    MS_BOOL bEn;
} MHalVpeSclOutputPortBufferConfig_t;

typedef struct
{
    MHalVpeSclOutputPortBufferConfig_t stCfg[6];
} MHalVpeSclOutputBufferConfig_t;

typedef struct
{
    MHalVpeDmaPort_e enOutPort;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHalVpeSclOutputSizeConfig_t;

typedef struct
{
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHalVpeSclWinSize_t;

typedef struct
{
    MHhalVpeSclInstance_e enSclInstance;
    MHalVpeSclWinSize_t stMaxWin;
    MHalVpeTopInputMode_e enTopIn;
    MHalSclInputPortMode_e enInputPortMode;
    MS_U32 enOutmode;
} MHalVpeSclCreate_t;

typedef struct
{
    MHalPixelFormat_e ePixelFormat;
    MHalPixelCompressMode_e eCompressMode;
    MS_U16 u16Width;
    MS_U16 u16Height;
} MHalVpeSclInputSizeConfig_t;

typedef struct
{
    MS_U16 nbFrmBufDvr : 1;
    MS_U16 nbFrmBufCam : 1;
    MS_U16 nbRealTime : 1;
    MS_U16 nReserved : 13;
} MHalVpeGetCap_t;

unsigned char MHalVpeIqDbgLevel(void *p);

unsigned char MHalVpeSclDbgLevel(void *p);

#endif
