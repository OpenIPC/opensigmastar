#ifndef _MHAL_CHIP_COMMON_VIF_DRV_PUB_MHAL_VIF_DATATYPE_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_PUB_MHAL_VIF_DATATYPE_H_

#include "../../../../include/common/mhal_common.h"

typedef int MHal_VIF_DEV;

typedef int MHal_VIF_CHN;

typedef int MHal_VIF_PORT;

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
    unsigned int u32HsyncHfb;
    unsigned int u32HsyncAct;
    unsigned int u32HsyncHbb;
    unsigned int u32VsyncVfb;
    unsigned int u32VsyncVact;
    unsigned int u32VsyncVbb;
    unsigned int u32VsyncVbfb;
    unsigned int u32VsyncVbact;
    unsigned int u32VsyncVbbb;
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
    unsigned int au32CompMask[2];
    MHal_VIF_ClkEdge_e eClkEdge;
    int as32AdChnId[4];
    MHal_VIF_DataYuvSeq_e eDataSeq;
    MHal_VIF_SyncCfg_t stSynCfg;
    MHal_VIF_DataType_e eInputDataType;
    unsigned char bDataRev;
    unsigned char eBitSwap;
    MHal_VIF_SyncAttr_t tSyncAttr;
};

typedef struct MHal_VIF_DevCfg_s MHal_VIF_DevCfg_t;

struct MHal_VIF_ChnStat_s
{
    unsigned int u32VbFail;
    unsigned char nReadIdx;
    unsigned char nWriteIdx;
    unsigned char nDequeueIdx;
    unsigned int nFrameStartCnt;
    unsigned int nFrameDoneCnt;
    unsigned int nDropFrameCnt;
    unsigned int nReceiveWidth;
    unsigned int nReceiveHeight;
    unsigned int nOutputWidth;
    unsigned int nOutputHeight;
    unsigned int nSubOutputWidth;
    unsigned int nSubOutputHeight;
    unsigned char eStatus[8];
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
    long long unsigned int u64PhyAddr[2];
    long long unsigned int u64PhyAddr_hdr[2];
    unsigned int u32Stride[2];
    short unsigned int nCropX;
    short unsigned int nCropY;
    short unsigned int nCropW;
    short unsigned int nCropH;
    long long unsigned int nPTS;
    MHal_VIF_BufStatus_e nStatus;
    MHalFieldType_e eFieldType;
    unsigned int nMiPriv;
    MHalPixelFormat_e ePixelFormat;
    MHalDataPrecision_e eDataPrec;
    long long unsigned int u64MetaInfo;
} __attribute__((packed, aligned(4)));

typedef struct MHal_VIF_RingBufElm_s MHal_VIF_RingBufElm_t;

typedef enum
{
    E_VIF_EVENT_FRAME_START = 0,
    E_VIF_EVENT_FRAME_END = 1,
    E_VIF_EVENT_LINE_COUNT_HIT0 = 2,
    E_VIF_EVENT_LINE_COUNT_HIT1 = 3,
    E_VIF_EVENT_MAX = 4,
} MHal_VIF_EventType_e;

typedef void (*MHal_VIF_EventCallback_fp)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);

typedef int (*MHal_VIF_GetPts_fp)(long long unsigned int *);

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
    unsigned int u32FrameModeLineCount;
    void (*OnFrameStart)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    void (*OnFrameLineCount)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    void (*OnFrameEnd)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    MHal_HDRSource_e eHDRSource;
    MS_U32 u32DmaFbcEnable;
};

typedef struct MHal_VIF_ChnCfg_s MHal_VIF_ChnCfg_t;

struct MHal_VIF_SubChnCfg_s
{
    MHal_VIF_FrameRate_e eFrameRate;
    void (*OnFrameEnd)(MHal_VIF_CHN, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
};

typedef struct MHal_VIF_SubChnCfg_s MHal_VIF_SubChnCfg_t;

struct MHal_VIFDev2SnrPadMuxConf_s
{
    MHal_SNR_PAD_ID_e eSNRPADId;
    MS_U32 u32PlaneID;
};

typedef struct MHal_VIFDev2SnrPadMuxConf_s MHal_VIFDev2SnrPadMuxConf_t;

#endif
