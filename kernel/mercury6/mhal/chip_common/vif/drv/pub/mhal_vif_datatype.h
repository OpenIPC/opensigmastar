#ifndef _CHIP_COMMON_VIF_DRV_PUB_MHAL_VIF_DATATYPE_H_
#define _CHIP_COMMON_VIF_DRV_PUB_MHAL_VIF_DATATYPE_H_

#include "../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"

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
    E_MHAL_VIF_WORK_MODE_MAX = 2,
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
} MHal_VIF_FrameRate_e;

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
    u8 eStatus[8];
};

typedef struct MHal_VIF_PortStat_s MHal_VIF_PortStat_t;

typedef enum
{
    E_VIF_BUF_EMPTY = 0,
    E_VIF_BUF_FILLING = 1,
    E_VIF_BUF_READY = 2,
    E_VIF_BUF_INVALID = 3,
    E_VIF_BUF_SKIP = 4,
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
} __attribute__((packed));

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

typedef enum
{
    E_VIF_RESET_FIFO = 0,
    E_VIF_RESET_WDMA = 1,
    E_VIF_RESET_FIFO_WDMA_GROUP = 2,
    E_VIF_RESET_MAX = 3,
} MHal_VIF_ResetType_e;

typedef enum
{
    E_VIF_GROUP_RESET_AFIFO = 0,
    E_VIF_GROOP_RESET_MAX = 1,
} MHal_VIF_GroupResetType_e;

typedef void (*MHal_VIF_EventCallback_fp)(MHal_VIF_DEV, MHal_VIF_EventType_e, MHal_VIF_RingBufElm_t *, void *);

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
    MHal_VIF_FrameRate_e eFrameRate;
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
    MHal_VIF_FrameRate_e eFrameRate;
    MS_U32 u32FieldCombine_En;
};

typedef struct MHal_VIF_PortCfg_s MHal_VIF_PortCfg_t;

struct MHal_VIFDev2SnrPadMux_s
{
    MHal_SNR_PAD_ID_e eSnrPad;
    MS_U32 nPlaneId[4];
};

typedef struct MHal_VIFDev2SnrPadMux_s MHal_VIFDev2SnrPadMux_t;

#endif
