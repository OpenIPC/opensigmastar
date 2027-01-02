#ifndef _OMXMFE_H_
#define _OMXMFE_H_

#include <pthread.h>
#include "tsemaphore.h"
#include "rate_control.h"
#include "queue.h"
#include "omx_base_port.h"
#include "omx_base_filter.h"
#include "extension_struct.h"
#include "OMX_Video.h"
#include "OMX_Types.h"
#include "OMX_Core.h"
#include "OMX_Component.h"

struct OMX_SEI_Data
{
    unsigned int length;
    unsigned char data[1024];
};

typedef struct OMX_SEI_Data OMX_SEI_Data;

struct OMX_SEI
{
    OMX_U32 count;
    OMX_SEI_Data userdata[4];
};

typedef struct OMX_SEI OMX_SEI;

struct OMX_SKIP_Parameters
{
    int Controlfps;
    int FrameIdx;
    int InitFrameCnt;
    int FrameCnt;
    OMX_TICKS nPreInputTimeStamp;
    OMX_TICKS nPreOutputTimeStamp;
};

typedef struct OMX_SKIP_Parameters OMX_SKIP_Parameters;

struct ENCODER_INFO
{
    OMX_U32 uNOW_FrameEncode_Duration;
    OMX_U32 uAVG_FrameEncode_Duration;
    OMX_U32 uMAX_FrameEncode_Duration;
    OMX_U32 uMIN_FrameEncode_Duration;
    OMX_U32 uTOTAL_FrameEncode_Duration;
    OMX_U32 uEncodedFrameCount;
    OMX_U32 uInEncoderFrameCount;
    OMX_U32 uOutEncoderFrameCount;
    OMX_U32 CostTimeUs_BeforeEncoding;
    OMX_U32 CostTimeUs_OfEncoding;
    OMX_U32 CostTimeUs_AfterEncoding;
    char EncodedFps[32];
    OMX_BUFFERHEADERTYPE sInputBuffer;
    OMX_BUFFERHEADERTYPE sOutputBuffer;
};

typedef struct mmap_data_vmfe mmap_data_vmfe;

struct mmap_data_vmfe
{
    OMX_VIDEO_PARAM_AVCTYPE sVideoAvcParam;
    OMX_VIDEO_PARAM_BITRATETYPE sVideoBitrate;
    OMX_VIDEO_PARAM_MOTIONVECTORTYPE sVideoMv;
    OMX_VIDEO_PARAM_H264_ROI sVideoROI[8];
    OMX_VIDEO_PARAM_H264_MSLICE sVideoMSlice;
    OMX_VIDEO_PARAM_H264_DBLOCKING sVideoDblcoking;
    OMX_VIDEO_PARAM_H264_INTER_PRED sVideoInterpred;
    OMX_VIDEO_PARAM_H264_DISPOSABLE sVideoDisposable;
    OMX_CONFIG_H264_COLOR2GREY sColor2Grey;
    OMX_CONFIG_VIDEO_Advanced_RC sAdRc;
    char cSourceFramerate[32];
    char cDestinationFramerate[32];
    omx_base_PortType sInputPort;
    omx_base_PortType sOutputPort;
    struct ENCODER_INFO sEncoderInfo;
};

struct OMXMFE_Component_Private
{
    omx_base_filter_PrivateType_FIELDS
    OMX_VIDEO_PARAM_AVCTYPE sVideoAvcParam;
    OMX_VIDEO_PARAM_REFERENCETYPE sVideoRefParam;
    OMX_VIDEO_PARAM_BITRATETYPE sVideoBitrate;
    OMX_VIDEO_PARAM_MOTIONVECTORTYPE sVideoMv;
    OMX_VIDEO_PARAM_H264_ROI sVideoROI[8];
    OMX_VIDEO_PARAM_H264_MSLICE sVideoMSlice;
    OMX_CONFIG_INTRAREFRESHVOPTYPE sVideoIntraVOPRefresh;
    OMX_VIDEO_PARAM_H264_DBLOCKING sVideoDblcoking;
    OMX_VIDEO_PARAM_H264_INTER_PRED sVideoInterpred;
    OMX_VIDEO_PARAM_H264_DISPOSABLE sVideoDisposable;
    OMX_CONFIG_H264_COLOR2GREY sColor2Grey;
    OMX_SEI sSEI;
    OMX_CONFIG_H264_FPS sFps;
    OMX_CONFIG_H264_NEWSEQ sNewSeq;
    OMX_CONFIG_VIDEO_NIGHTSCENE sNightScene;
    int mfefd;
    OMX_BOOL bChangedROIConfig[8];
    OMX_BOOL bChangedMSliceConfig;
    OMX_BOOL bChangedIntraVOPRefreshConfig;
    OMX_BOOL bChangedColor2Grey;
    OMX_BOOL bChangedNewSeq;
    OMX_U32 nChangedNewSeqSkipCnt;
    OMX_BOOL bEncIsBusy;
    OMX_U32 nCompId;
    OMX_U32 nFixMemId;
    OMX_U32 uMAX_FrameEncode_Duration;
    OMX_U32 uMIN_FrameEncode_Duration;
    OMX_U32 uAVG_FrameEncode_Duration;
    OMX_U32 uTOTAL_FrameEncode_Duration;
    OMX_U32 uFrameCount;
    OMX_U32 uInEncoderFrameCount;
    OMX_U32 uOutEncoderFrameCount;
    OMX_SKIP_Parameters sSkip;
    FramerateCounterCtx sFpsCountCtx;
    OMX_CONFIG_VIDEO_Advanced_RC sAdRc;
    OMX_U32 nSkipBufCount;
    OMX_TICKS nLastTimeStamp;
    OMX_U32 uOneGOPTotalBits;
    OMX_TICKS nLastIFrameTS;
    pthread_mutex_t config_mutex;
    mmap_data_vmfe *pProcData;
    OMX_U32 PreSeqWidth;
    OMX_U32 PreSeqHeight;
    OMX_VIDEO_PARAM_VUI sVideoVUI;
    OMX_VIDEO_PARAM_MemShrink encoder_memory;
};

typedef struct OMXMFE_Component_Private OMXMFE_Component_Private;

#endif
