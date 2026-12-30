#ifndef _MHAL_VIF_DATATYPE_H_
#define _MHAL_VIF_DATATYPE_H_

#include <linux/types.h>
#include "mhal_common.h"

typedef int MHal_VIF_DEV;

typedef int MHal_VIF_CHN;

typedef int MHal_VIF_PORT;

#define MHAL_SUCCESS (0)

typedef enum
{
    E_MHAL_VIF_WORK_MODE_1MULTIPLEX = 0,
    E_MHAL_VIF_WORK_MODE_2MULTIPLEX = 1,
    E_MHAL_VIF_WORK_MODE_4MULTIPLEX = 2,
    E_MHAL_VIF_WORK_MODE_RAW_REALTIME = 3,
    E_MHAL_VIF_WORK_MODE_RAW_FRAMEMODE = 4,
    E_MHAL_VIF_WORK_MODE_MAX = 5,
} MHal_VIF_WorkMode_e;

typedef enum
{
    E_MHAL_VIF_PORT_WORK_MODE_REALTIME = 0,
    E_MHAL_VIF_PORT_WORK_MODE_FRAMEMODE = 1,
    E_MHAL_VIF_PORT_WORK_MODE_MAX = 2,
} MHal_VIF_PortWorkMode_e;

typedef enum
{
    E_MHAL_VIF_INPUT_DATA_VUVU = 0,
    E_MHAL_VIF_INPUT_DATA_UVUV = 1,
    E_MHAL_VIF_INPUT_DATA_UYVY = 0,
    E_MHAL_VIF_INPUT_DATA_VYUY = 1,
    E_MHAL_VIF_INPUT_DATA_YUYV = 2,
    E_MHAL_VIF_INPUT_DATA_YVYU = 3,
    E_MHAL_VIF_DATA_YUV_MAX = 4,
} MHal_VIF_DataYuvSeq_e;

typedef enum
{
    E_MHAL_VIF_VSYNC_FIELD = 0,
    E_MHAL_VIF_VSYNC_PULSE = 1,
} MHal_VIF_Vsync_e;

typedef enum
{
    E_MHAL_VIF_VSYNC_NEG_HIGH = 0,
    E_MHAL_VIF_VSYNC_NEG_LOW = 1,
} MHal_VIF_VsyncNeg_e;

typedef enum
{
    E_MHAL_VIF_HSYNC_VALID_SINGNAL = 0,
    E_MHAL_VIF_HSYNC_PULSE = 1,
} MHal_VIF_Hsync_e;

typedef enum
{
    E_MHAL_VIF_HSYNC_NEG_HIGH = 0,
    E_MHAL_VIF_HSYNC_NEG_LOW = 1,
} MHal_VIF_HsyncNeg_e;

typedef enum
{
    E_MHAL_VIF_VSYNC_NORM_PULSE = 0,
    E_MHAL_VIF_VSYNC_VALID_SINGAL = 1,
} MHal_VIF_VsyncValid_e;

typedef enum
{
    E_MHAL_VIF_VSYNC_VALID_NEG_HIGH = 0,
    E_MHAL_VIF_VSYNC_VALID_NEG_LOW = 1,
} MHal_VIF_VsyncValidNeg_e;

typedef enum
{
    E_MHAL_VI_DATA_TYPE_YUV = 0,
    E_MHAL_VI_DATA_TYPE_RGB = 1,
    E_MHAL_VI_DATA_TYPE_MAX = 2,
} MHal_VIF_DataType_e;

typedef enum
{
    E_MHAL_VIF_FRAMERATE_FULL = 0,
    E_MHAL_VIF_FRAMERATE_HALF = 1,
    E_MHAL_VIF_FRAMERATE_QUARTER = 2,
    E_MHAL_VIF_FRAMERATE_OCTANT = 3,
    E_MHAL_VIF_FRAMERATE_THREE_QUARTERS = 4,
    E_MHAL_VIF_FRAMERATE_MANUAL = 5,
    E_MHAL_VIF_FRAMERATE_MAX = 6,
} MHal_VIF_FrameRate_e;

struct MHal_VIF_TimingBlank_s
{
    u32 u32HsyncHfb;
    u32 u32HsyncAct;
    u32 u32HsyncHbb;
    u32 u32VsyncVfb;
    u32 u32VsyncVact;
    u32 u32VsyncVbb;
    u32 u32VsyncVbfb;
    u32 u32VsyncVbact;
    u32 u32VsyncVbbb;
};

typedef struct MHal_VIF_TimingBlank_s MHal_VIF_TimingBlank_t;

struct MHal_VIF_SyncCfg_s
{
    MHal_VIF_Vsync_e eVsync;
    MHal_VIF_VsyncNeg_e eVsyncNeg;
    MHal_VIF_Hsync_e eHsync;
    MHal_VIF_HsyncNeg_e eHsyncNeg;
    MHal_VIF_VsyncValid_e eVsyncValid;
    MHal_VIF_VsyncValidNeg_e eVsyncValidNeg;
    MHal_VIF_TimingBlank_t stTimingBlank;
};

typedef struct MHal_VIF_SyncCfg_s MHal_VIF_SyncCfg_t;

struct MHal_VIF_DevCfg_s
{
    MHal_VIF_IntfMode_e eIntfMode;
    MHal_VIF_WorkMode_e eWorkMode;
    MHalHDRType_e eHDRMode;
    u32 au32CompMask[2];
    MHal_VIF_ClkEdge_e eClkEdge;
    int as32AdChnId[4];
    MHal_VIF_DataYuvSeq_e eDataSeq;
    MHal_VIF_SyncCfg_t stSynCfg;
    MHal_VIF_DataType_e eInputDataType;
    u8 bDataRev;
    u8 eBitSwap;
    MHal_VIF_SyncAttr_t tSyncAttr;
};

typedef struct MHal_VIF_DevCfg_s MHal_VIF_DevCfg_t;

struct MHal_VIF_ChnStat_s
{
    u32 u32VbFail;
    u8 nReadIdx;
    u8 nWriteIdx;
    u8 nDequeueIdx;
    u32 nFrameStartCnt;
    u32 nFrameDoneCnt;
    u32 nDropFrameCnt;
    u32 nReceiveWidth;
    u32 nReceiveHeight;
    u32 nOutputWidth;
    u32 nOutputHeight;
    u32 nSubOutputWidth;
    u32 nSubOutputHeight;
    u8 eStatus[8];
};

typedef struct MHal_VIF_ChnStat_s MHal_VIF_ChnStat_t;

typedef enum
{
    E_VIF_BUF_EMPTY = 0,
    E_VIF_BUF_FILLING = 1,
    E_VIF_BUF_READY = 2,
    E_VIF_BUF_INVALID = 3,
} MHal_VIF_BufStatus_e;

struct MHal_VIF_RingBufElm_s
{
    u64 u64PhyAddr[2];
    u64 u64PhyAddr_hdr[2];
    u32 u32Stride[2];
    u16 nCropX;
    u16 nCropY;
    u16 nCropW;
    u16 nCropH;
    u64 nPTS;
    MHal_VIF_BufStatus_e nStatus;
    MHalFieldType_e eFieldType;
    u32 nMiPriv;
    MHalPixelFormat_e ePixelFormat;
    MHalDataPrecision_e eDataPrec;
    u64 u64MetaInfo;
    u32 u32DropFrame;
} __attribute__((packed, aligned(4)));

typedef struct MHal_VIF_RingBufElm_s MHal_VIF_RingBufElm_t;

typedef enum
{
    E_VIF_EVENT_FRAME_START = 0,
    E_VIF_EVENT_FRAME_END = 1,
    E_VIF_EVENT_LINE_COUNT_HIT0 = 2,
    E_VIF_EVENT_LINE_COUNT_HIT1 = 3,
    E_VIF_EVENT_FIFO_FULL = 4,
    E_VIF_EVENT_MAX = 5,
} MHal_VIF_EventType_e;

typedef struct
{
    MS_S32 (*alloc)(MS_U8 *, MS_U32, MS_PHYADDR *);
    MS_S32 (*free)(MS_PHYADDR);
    void *(*map)(MS_PHYADDR, MS_U32, MS_BOOL);
    void (*unmap)(void *);
    MS_S32 (*flush_cache)(void *, MS_U32);
} MHalAllocPhyMem_t;

struct MHal_VIF_ChnCfg_s
{
    MHalWindowRect_t stCapRect;
    MHalFieldType_e eCapSel;
    MHalFrameScanMode_e eScanMode;
    MHalPixelFormat_e ePixFormat;
    MHalDataPrecision_e eDataPrec;
    MHal_VIF_FrameRate_e eFrameRate;
    u32 u32FrameModeLineCount;
    void (*OnFrameStart)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    void (*OnFrameLineCount)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    void (*OnFrameEnd)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    MHal_HDRSource_e eHDRSource;
    MS_U32 u32DmaFbcEnable;
};

typedef struct MHal_VIF_ChnCfg_s MHal_VIF_ChnCfg_t;

struct MHal_VIF_PipeCfg_s
{
    MS_U32 u32PipeEnable;
    MS_U32 u32H_DNSample_EN;
};

typedef struct MHal_VIF_PipeCfg_s MHal_VIF_PipeCfg_t;

struct MHal_VIF_PortCfg_s
{
    MHalPixelFormat_e eOutPixFormat;
    MS_U32 u32Port_EN;
    MS_U32 u32DmaFbcEnable;
    MHalWindowRect_t stInputCropWind;
    MHal_VIF_PortWorkMode_e eVifPipeWorkMode;
    MS_U32 u32OutputHeight;
    MS_U32 u32OutputWidth;
};

typedef struct MHal_VIF_PortCfg_s MHal_VIF_PortCfg_t;

struct MHal_VIFDev2SnrPadMuxConf_s
{
    MHal_SNR_PAD_ID_e eSNRPADId;
    MS_U32 u32PlaneID;
};

typedef struct MHal_VIFDev2SnrPadMuxConf_s MHal_VIFDev2SnrPadMuxConf_t;

typedef enum
{
    E_VIF_RESET_FIFO = 0,
    E_VIF_RESET_WDMA = 1,
    E_VIF_RESET_MAX = 2,
} MHal_VIF_ResetType_e;

typedef void (*MHal_VIF_EventCallback_fp)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);

typedef s32 (*MHal_VIF_GetPts_fp)(u64 *);

#endif
