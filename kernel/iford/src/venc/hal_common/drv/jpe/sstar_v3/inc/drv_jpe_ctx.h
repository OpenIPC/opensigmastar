#ifndef _IMPL_VENC_HAL_COMMON_DRV_JPE_SSTAR_V3_INC_DRV_JPE_CTX_H_
#define _IMPL_VENC_HAL_COMMON_DRV_JPE_SSTAR_V3_INC_DRV_JPE_CTX_H_

#include "../../../../hal/common/inc/mhve_def.h"
#include "../../../../hal/iford/jpe/inc/hal_jpe_defs.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_marker.h"
#include "drv_jpe_rc.h"

typedef struct
{
    u8 u8FrameQf;
    u8 u8YQTable[64];
    u8 u8CQTable[64];
    u32 u32EncBit;
    s32 s32BufLevel;
    jpe_rc_pic_t stRc;
    jpe_seq_t stSeq;
} ST_JpeRCEncParam;

typedef struct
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
    ST_JpeBuffer stJpeOutBuffer;
} ST_JpeCtxInOutBufParams;

typedef struct
{
    u64 u64OutMiuAddrFrameStart;
    u32 u32OutputSize;
    u32 u32HeaderLen;
    u8 u8Qfactor;
} ST_JpeBitStreamInfo;

typedef struct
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
} ST_JpeCtxTimeRecorder;

typedef struct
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
    ST_JpeCtxTimeRecorder stTimeRecorder[2];
} ST_JpeCtxMonitor;

typedef struct
{
    u32 u32EndAddr;
    u32 u32MagicNum;
    u32 u32ReadPtr;
    u32 u32BaseAddr;
    u32 u32WritePtr;
} ST_BspRingHwEntry;

typedef struct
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
    ST_JpeBuffer stEntryBuffer;
} ST_BspOutputRing;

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
    ST_JpeHeaderMarker stJpeHeaderMarker;
    ST_JpeCtxMonitor stJpeCtxMonitor;
    ST_JpeEncParams stJpeEncParams;
    ST_JpeRegParams *pstJpeRegParams;
    ST_JpeRCEncParam stRCEncParam;
    ST_JpeCtxInOutBufParams stJpeCtxInOutBufParams;
    ST_JpeEncTask tEncTaskQueue[2];
    u8 u8OneEsRingEnable;
    ST_BspOutputRing stBspOutputRing[2];
    ST_JpeBuffer stJpeQnsBuffer;
    ST_JpeBuffer stInternalBuf;
    u64 u64OutMiuAddrFrameEnd;
    u8 u8UseTmpBspRing;
    u8 u8IsTmpBspRingEmpty;
} JpeCtx_t;

JpeCtx_t *DrvJpeCtxAcquire(void *pstJpeDevHandle, u32 u32InstId);

ST_JpeEncTask *DrvJpeCtxGetCurrEncTask(JpeCtx_t *pstJpeCtx);

s32 DrvJpeCtxRelease(JpeCtx_t *pstJpeCtx);

int DrvJpeCtxStreamOn(JpeCtx_t *pstJpeCtx, u8 u8On, ST_JpeBuffer *pstInternalBuf, ST_JpeBuffer *pstOutEsRingBuf, ST_JpeBuffer *pstTmpOutEsRingBuf);

s32 DrvJpeCtxReset(JpeCtx_t *pstJpeCtx);

s32 DrvJpeCtxEncodeFrame(JpeCtx_t *pstJpeCtx, void *pstTaskInfo);

const u32 DrvJpeCtxQueryInternalBufferSize(void);

s32 DrvJpeCtxEncodeDone(JpeCtx_t *pstJpeCtx, ST_JpeBitStreamInfo *pstBitStreamInfo);

s32 DrvJpeCtxEncodeCancel(JpeCtx_t *pstJpeCtx);

codec_status_e DrvJpeCtxCheckInstanceStatus(JpeCtx_t *pstJpeCtx);

int DrvJpeCtxUpdateBspRingReadPtr(JpeCtx_t *pstJpeCtx, u64 u64PhyAddr, u32 u32Size);

#endif
