#ifndef _DRV_JPE_CTX_H_
#define _DRV_JPE_CTX_H_

typedef struct DRV_JPE_CTX_BitStreamInfo_s DRV_JPE_CTX_BitStreamInfo_t;
typedef struct DRV_JPE_CTX_BspOutputRing_s DRV_JPE_CTX_BspOutputRing_t;
typedef struct DRV_JPE_CTX_BspRingHwEntry_s DRV_JPE_CTX_BspRingHwEntry_t;
typedef struct DRV_JPE_CTX_InOutBufParams_s DRV_JPE_CTX_InOutBufParams_t;
typedef struct DRV_JPE_CTX_Monitor_s DRV_JPE_CTX_Monitor_t;
typedef struct DRV_JPE_CTX_RcEncParams_s DRV_JPE_CTX_RcEncParams_t;
typedef struct DRV_JPE_CTX_TimeRecorder_s DRV_JPE_CTX_TimeRecorder_t;
typedef struct DRV_JPE_MARKER_S_s DRV_JPE_MARKER_S_t;
typedef struct HAL_JPE_DEFS_EncParams_s HAL_JPE_DEFS_EncParams_t;
typedef struct HAL_JPE_DEFS_EncTask_s HAL_JPE_DEFS_EncTask_t;
typedef struct HAL_JPE_DEFS_JpeBuffer_s HAL_JPE_DEFS_JpeBuffer_t;
typedef struct HAL_JPE_DEFS_RegParams_s HAL_JPE_DEFS_RegParams_t;

#include "cam_os_wrapper.h"
#include "drv_jpe_marker.h"
#include "drv_jpe_rc.h"
#include "drv_types.h"
#include "hal_jpe_defs.h"
#include "mhve_def.h"

struct DRV_JPE_CTX_RcEncParams_s
{
    u8 u8FrameQf;
    u8 u8YQTable[64];
    u8 u8CQTable[64];
    u32 u32EncBit;
    s32 s32BufLevel;
    jpe_rc_pic_t stRc;
    jpe_seq_t stSeq;
};

typedef struct DRV_JPE_CTX_RcEncParams_s DRV_JPE_CTX_RcEncParams_t;

struct DRV_JPE_CTX_InOutBufParams_s
{
    input_mode_e eInputMode;
    u32 u32Pitch;
    u64 u64miuYInputAddr;
    u64 u64miuCInputAddr;
    void *pCmdq;
    u16 u16FrameIndex;
    u16 u16RingStartLine;
    u16 u16RingHeight;
    u32 u32Gradient;
    u8 u8HskEnable;
    u8 u8RgnAttached;
    HAL_JPE_DEFS_JpeBuffer_t stJpeOutBuffer;
};

typedef struct DRV_JPE_CTX_InOutBufParams_s DRV_JPE_CTX_InOutBufParams_t;

struct DRV_JPE_CTX_BitStreamInfo_s
{
    u64 u64OutMiuAddrFrameStart;
    u32 u32OutputSize;
    u32 u32HeaderLen;
    u8 u8Qfactor;
};

typedef struct DRV_JPE_CTX_BitStreamInfo_s DRV_JPE_CTX_BitStreamInfo_t;

struct DRV_JPE_CTX_TimeRecorder_s
{
    CamOsTimespec_t stRcCalcStart;
    uint64 u64TotalByte;
    uint64 u32TotalFrame;
    uint32 u32Kbps;
    uint32 u32FpsX100;
    uint64 u64TotalTime;
    uint32 u32AvTimeMs;
    uint64 u64TotalFireTime;
    uint32 u32AvFireTimeMs;
    uint64 u64TotalIsrTime;
    uint32 u32AvIsrTimeMs;
    uint64 u64TotalIsrDoneTime;
    uint32 u64AvIsrDoneTime;
    uint64 u64TotalDoneTime;
    uint32 u32AvDoneTime;
    uint32 u64AvDoneStartTime;
};

typedef struct DRV_JPE_CTX_TimeRecorder_s DRV_JPE_CTX_TimeRecorder_t;

struct DRV_JPE_CTX_Monitor_s
{
    uint32 u32InQueueFrames;
    uint32 u32FireIn;
    uint32 u32FireOut;
    uint32 u32DoneIn;
    uint32 u32DoneOut;
    uint32 u32CancelIn;
    uint32 u32CancelOut;
    uint32 u32BarrierIn;
    uint32 u32BarrierOut;
    DRV_JPE_CTX_TimeRecorder_t stTimeRecorder[2];
};

typedef struct DRV_JPE_CTX_Monitor_s DRV_JPE_CTX_Monitor_t;

struct DRV_JPE_CTX_BspRingHwEntry_s
{
    u32 u32EndAddr;
    u32 u32MagicNum;
    u32 u32ReadPtr;
    u32 u32BaseAddr;
    u32 u32WritePtr;
};

typedef struct DRV_JPE_CTX_BspRingHwEntry_s DRV_JPE_CTX_BspRingHwEntry_t;

struct DRV_JPE_CTX_BspOutputRing_s
{
    u64 u64EndAddr;
    u32 u32MagicNum;
    u32 u32ReadOffset;
    u64 u64BaseAddr;
    u32 u32WriteOffset;
    u32 u32SizePendingReleased;
    void *pVirBaseAddr;
    void *pVirEndAddr;
    u32 u32RingBufSize;
    HAL_JPE_DEFS_JpeBuffer_t stEntryBuffer;
};

typedef struct DRV_JPE_CTX_BspOutputRing_s DRV_JPE_CTX_BspOutputRing_t;

typedef enum
{
    E_CHANNEL_STATUS_NONE = 0,
    E_CHANNEL_STATUS_INITED = 1,
    E_CHANNEL_STATUS_ALREADY = 2,
    E_CHANNEL_STATUS_OFF = 3,
} E_CHANNEL_STATUS;

typedef struct
{
    void *pJpeDev;
    u8 u8UserMode;
    E_CHANNEL_STATUS eStreamOn;
    s32 iIndex;
    u32 u32DevId;
    u64 u64FrameNum;
    u32 u32CmdqCmdCount;
    void *pCmdqInst;
    void *pCmdqBuf;
    CamOsMutex_t stJpeCtxMutex;
    CamOsMutex_t stParamsMutex;
    DRV_JPE_MARKER_S_t stJpeHeaderMarker;
    DRV_JPE_CTX_Monitor_t stJpeCtxMonitor;
    HAL_JPE_DEFS_EncParams_t stJpeEncParams;
    HAL_JPE_DEFS_RegParams_t *pstJpeRegParams;
    DRV_JPE_CTX_RcEncParams_t stRCEncParam;
    DRV_JPE_CTX_InOutBufParams_t stJpeCtxInOutBufParams;
    HAL_JPE_DEFS_EncTask_t tEncTaskQueue[2];
    u8 u8OneEsRingEnable;
    DRV_JPE_CTX_BspOutputRing_t stBspOutputRing[2];
    HAL_JPE_DEFS_JpeBuffer_t stJpeQnsBuffer;
    HAL_JPE_DEFS_JpeBuffer_t stInternalBuf;
    u64 u64OutMiuAddrFrameEnd;
    u8 u8UseTmpBspRing;
    u8 u8IsTmpBspRingEmpty;
    u64 u64ResetBspWritePtr;
} JpeCtx_t;

JpeCtx_t *DRV_JPE_CTX_Acquire(void *pstJpeDevHandle, u32 u32InstId);

s32 DRV_JPE_CTX_Release(JpeCtx_t *pstJpeCtx);

int DRV_JPE_CTX_StreamOn(JpeCtx_t *pstJpeCtx, u8 u8On, HAL_JPE_DEFS_JpeBuffer_t *pstInternalBuf, HAL_JPE_DEFS_JpeBuffer_t *pstOutEsRingBuf, HAL_JPE_DEFS_JpeBuffer_t *pstTmpOutEsRingBuf);

s32 DRV_JPE_CTX_Reset(JpeCtx_t *pstJpeCtx);

s32 DRV_JPE_CTX_EncodeFrame(JpeCtx_t *pstJpeCtx, void *pstTaskInfo);

u32 DRV_JPE_CTX_QueryInternalBufferSize(void);

s32 DRV_JPE_CTX_EncodeDone(JpeCtx_t *pstJpeCtx, DRV_JPE_CTX_BitStreamInfo_t *pstBitStreamInfo);

void DRV_JPE_CTX_EncodeAbort(JpeCtx_t *pstJpeCtx);

s32 DRV_JPE_CTX_EncodeCancel(JpeCtx_t *pstJpeCtx);

codec_status_e DRV_JPE_CTX_CheckInstanceStatus(JpeCtx_t *pstJpeCtx);

int DRV_JPE_CTX_UpdateBspRingReadPtr(JpeCtx_t *pstJpeCtx, u64 u64PhyAddr, u32 u32Size);

#endif
