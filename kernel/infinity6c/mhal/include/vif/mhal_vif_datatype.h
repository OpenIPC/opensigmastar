#ifndef _MHAL_VIF_DATATYPE_H_
#define _MHAL_VIF_DATATYPE_H_

#include "../common/mhal_common.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef int MHal_VIF_DEV;

typedef int MHal_VIF_GROUP;

typedef unsigned int MHal_VIF_CHN;

typedef unsigned int MHal_VIF_PHY;

typedef unsigned int MHal_VIF_PIPE;

typedef unsigned int MHal_VIF_PORT;

typedef enum
{
    E_MHAL_VIF_MULTIPLEX_MODE_1CH = 0,
    E_MHAL_VIF_MULTIPLEX_MODE_2CH = 1,
    E_MHAL_VIF_MULTIPLEX_MODE_4CH = 2,
    E_MHAL_VIF_MULTIPLEX_MODE_MAX = 3,
} MHal_VIF_MultiplexMode_e;

typedef enum
{
    E_MHAL_VIF_WORK_MODE_REALTIME = 0,
    E_MHAL_VIF_WORK_MODE_FRAMEMODE = 1,
    E_MHAL_VIF_WORK_MODE_REALTIME_MULTICAM = 2,
    E_MHAL_VIF_WORK_MODE_MAX = 3,
} MHal_VIF_WorkMode_e;

typedef enum
{
    E_MHAL_VIF_FRAMERATE_FULL = 0,
    E_MHAL_VIF_FRAMERATE_HALF = 1,
    E_MHAL_VIF_FRAMERATE_QUARTER = 2,
    E_MHAL_VIF_FRAMERATE_OCTANT = 3,
    E_MHAL_VIF_FRAMERATE_THREE_QUARTERS = 4,
    E_MHAL_VIF_FRAMERATE_MANUAL = 5,
    E_MHAL_VIF_FRAMERATE_MAX = 6,
} MHal_VifFrameRate_e;

struct MHal_VIF_GroupCfg_s
{
    MHal_VIF_IntfMode_e eIntfMode;
    MHal_VIF_MultiplexMode_e eMultiplexMode;
    MHalHDRType_e eHDRMode;
    MHal_VIF_ClkEdge_e eClkEdge;
    MHal_VIF_SyncAttr_t tSyncAttr;
    MHal_VIF_MclkSource_e eMclk;
    MHalFrameScanMode_e eScanMode;
};

typedef struct MHal_VIF_GroupCfg_s MHal_VIF_GroupCfg_t;

struct MHal_VIF_PortStat_s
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
    u8 eStatus[4];
    u64 u64Addr[4];
};

typedef struct MHal_VIF_PortStat_s MHal_VIF_PortStat_t;

struct MHal_VifPatGenCfg_s
{
    u32 nWidth;
    u32 nHeight;
    u32 nFps;
    u32 nFieldModeEnable;
    u8 nChn;
    u8 nEnable;
    u16 RESERVED;
    MHalPixelFormat_e eInputFmt;
};

typedef struct MHal_VifPatGenCfg_s MHal_VifPatGenCfg_t;

typedef enum
{
    E_VIF_BUF_EMPTY = 0,
    E_VIF_BUF_FILLING = 1,
    E_VIF_BUF_READY = 2,
    E_VIF_BUF_INVALID = 3,
    E_VIF_BUF_SKIP = 4,
    E_VIF_BUF_DROP = 5,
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
    u64 nMiPriv;
    MHalPixelFormat_e ePixelFormat;
    MHalDataPrecision_e eDataPrec;
    u64 u64MetaInfo;
    u32 u32DropFrame;
    MHalCrcMode_e eCrcMode;
    u8 u8SkipFrame;
} __attribute__((packed, aligned(4)));

typedef struct MHal_VIF_RingBufElm_s MHal_VIF_RingBufElm_t;

typedef enum
{
    E_VIF_EVENT_FRAME_START = 0,
    E_VIF_EVENT_FRAME_END = 1,
    E_VIF_EVENT_LINE_COUNT_HIT0 = 2,
    E_VIF_EVENT_LINE_COUNT_HIT1 = 3,
    E_VIF_EVENT_FIFO_FULL = 4,
    E_VIF_EVENT_IRLED_START = 5,
    E_VIF_EVENT_IRLED_END = 6,
    E_VIF_EVENT_MAX = 7,
} MHal_VIF_EventType_e;

typedef enum
{
    E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE = 0,
    E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC = 1,
    E_VIF_FRAME_EVENT_WDMA_FRAME_START = 2,
    E_VIF_FRAME_EVENT_WDMA_DONE = 3,
    E_VIF_FRAME_EVENT_WDMA_LINE_CNT = 4,
    E_VIF_FRAME_EVENT_MAX = 5,
} MHal_VIF_FrameEventType_e;

typedef enum
{
    E_VIF_RESET_FIFO = 0,
    E_VIF_RESET_WDMA = 1,
    E_VIF_RESET_FIFO_WDMA_GROUP = 2,
    E_VIF_RESET_MAX = 3,
} MHal_VIF_ResetType_e;

typedef void (*MHal_VIF_EventCallback_fp)(MHal_VIF_DEV, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);

typedef void (*MHal_VIF_FrameEventCallback_fp)(MHal_VIF_PIPE, MHal_VIF_PORT, MHal_VIF_FrameEventType_e, void *);

typedef s32 (*MHal_VIF_GetPts_fp)(u64 *);

typedef struct
{
    MS_S32 (*alloc)(MHal_VIF_DEV, MS_U8 *, MS_U32, MS_PHYADDR *);
    MS_S32 (*free)(MHal_VIF_DEV, MS_PHYADDR);
    void *(*map)(MS_PHYADDR, MS_U32, MS_BOOL);
    void (*unmap)(void *);
    MS_S32 (*flush_cache)(void *, MS_U32);
} MHalAllocPhyMem_t;

struct MHal_VIF_DevCfg_s
{
    MHalWindowRect_t stCapRect;
    MHalPixelFormat_e ePixFormat;
    MHalDataPrecision_e eDataPrec;
    MHal_VifFrameRate_e eFrameRate;
    u32 u32FrameModeLineCount;
    void (*OnFrameStart)(MHal_VIF_DEV, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    void (*OnFrameLineCount)(MHal_VIF_DEV, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    void (*OnFrameEnd)(MHal_VIF_DEV, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
    void (*OnFrameDone)(MHal_VIF_DEV, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);
};

typedef struct MHal_VIF_DevCfg_s MHal_VIF_DevCfg_t;

struct MHal_VIF_PipeCfg_s
{
    MS_U32 u32PipeEnable;
    MS_U32 u32H_DNSample_EN;
};

typedef struct MHal_VIF_PipeCfg_s MHal_VIF_PipeCfg_t;

struct MHal_VIF_PortCfg_s
{
    MS_U32 u32Port_EN;
    MS_U32 u32DmaFbcEnable;
    MHalWindowRect_t stInputCropWind;
    MS_U32 u32OutputHeight;
    MS_U32 u32OutputWidth;
    MHal_VIF_WorkMode_e eWorkMode;
    MHalPixelFormat_e eOutPixFormat;
    MHal_VifFrameRate_e eFrameRate;
    MS_U32 u32FieldCombine_En;
    MHalPixelCompressMode_e ePixelCompressMode;
    MS_U32 u32HdrPipe;
};

typedef struct MHal_VIF_PortCfg_s MHal_VIF_PortCfg_t;

struct MHal_VIFDev2SnrPadMux_s
{
    MHal_SNR_PAD_ID_e eSnrPad;
    MS_U32 nPlaneId[4];
};

typedef struct MHal_VIFDev2SnrPadMux_s MHal_VIFDev2SnrPadMux_t;

typedef enum
{
    E_MHAL_AFIFO_ID_0 = 0,
    E_MHAL_AFIFO_ID_1 = 1,
    E_MHAL_AFIFO_ID_2 = 2,
    E_MHAL_AFIFO_ID_3 = 3,
    E_MHAL_AFIFO_MAX = 4,
    E_MHAL_AFIFO_ID_NA = 255,
} MHal_AFIFO_ID_e;

struct MHal_VIF_FIFO_Info_s
{
    MS_U32 u32FIFO_Size;
    MS_U32 u32Merged;
};

typedef struct MHal_VIF_FIFO_Info_s MHal_VIF_FIFO_Info_t;

typedef struct
{
    u64 u64Pts;
    u64 u64MetaData;
    u64 u64DoneBase;
    u64 u64CurrentWrite;
    u8 u8ValidCnt;
    u8 u8WdmaInactive;
} MHal_VIF_FrameInfo_t;

#endif
