#ifndef _OMX_VIDEOSRC_COMPONENT_H_
#define _OMX_VIDEOSRC_COMPONENT_H_

#include <pthread.h>
#include "tsemaphore.h"
#include "rate_control.h"
#include "queue.h"
#include "omx_gop.h"
#include "omx_base_port.h"
#include "omx_base_component.h"
#include "extension_struct.h"
#include "OMX_Video.h"
#include "OMX_Types.h"
#include "OMX_IVCommon.h"
#include "OMX_Core.h"
#include "OMX_Component.h"

enum OMX_VIDEOSRC_SCLDMA_MEMTYPE
{
    OMX_VIDEOSRC_SCLDMA_MEM_FRM = 0,
    OMX_VIDEOSRC_SCLDMA_MEM_SNP = 1,
    OMX_VIDEOSRC_SCLDMA_MEM_IMI = 2,
    OMX_VIDEOSRC_SCLDMA_MEM_FRM2 = 3,
    OMX_VIDEOSRC_SCLDMA_MEM_NUM = 4,
};

typedef enum OMX_VIDEOSRC_SCLDMA_MEMTYPE OMX_VIDEOSRC_SCLDMA_MEMTYPE;
struct OMX_VIDEOSRC_TIMING_TYPE
{
    OMX_U8 bInterlaced;
    OMX_U16 u16Htotal;
    OMX_U16 u16Vtotal;
    OMX_U16 u16Vfrequency;
};

typedef struct OMX_VIDEOSRC_TIMING_TYPE OMX_VIDEOSRC_TIMING_TYPE;

struct OMX_VIDEOSRC_WINDOW_TYPE
{
    OMX_U16 u16X;
    OMX_U16 u16Y;
    OMX_U16 u16Width;
    OMX_U16 u16Height;
};

typedef struct OMX_VIDEOSRC_WINDOW_TYPE OMX_VIDEOSRC_WINDOW_TYPE;

struct OMX_VIDEOSRC_BASEYC
{
    OMX_U32 u32Base_Y;
    OMX_U32 u32Base_C;
};

typedef struct OMX_VIDEOSRC_BASEYC OMX_VIDEOSRC_BASEYC;

struct OMX_VIDEOSRC_HVSP_INPUT_TYPE
{
    OMX_VIDEO_SOURCETYPE eOmxVideoInput;
    OMX_COLOR_FORMATTYPE eOmxVideoColor;
    OMX_VIDEOSRC_TIMING_TYPE stVideoTiming;
    OMX_VIDEOSRC_WINDOW_TYPE stCaptureWin;
};

typedef struct OMX_VIDEOSRC_HVSP_INPUT_TYPE OMX_VIDEOSRC_HVSP_INPUT_TYPE;

struct OMX_VIDEOSRC_HVSP_OUTPUT_TYPE
{
    OMX_COLOR_FORMATTYPE eOmxVideoColor;
    OMX_VIDEOSRC_TIMING_TYPE stVideoTiming;
    OMX_VIDEOSRC_WINDOW_TYPE stDisplayWin;
};

typedef struct OMX_VIDEOSRC_HVSP_OUTPUT_TYPE OMX_VIDEOSRC_HVSP_OUTPUT_TYPE;

struct OMX_VIDEOSRC_HVSP_SCALE_TYPE
{
    OMX_U16 u16CapWidth;
    OMX_U16 u16CapHeight;
    OMX_U16 u16DispWidth;
    OMX_U16 u16DispHeight;
    OMX_U8 bCropEn;
    OMX_VIDEOSRC_WINDOW_TYPE stCropWin;
};

typedef struct OMX_VIDEOSRC_HVSP_SCALE_TYPE OMX_VIDEOSRC_HVSP_SCALE_TYPE;

struct OMX_VIDEOSRC_SCLDMA_BUFF_TYPE
{
    OMX_U32 u32DeviceId;
    OMX_U32 u32Events;
    OMX_COLOR_FORMATTYPE eColor;
    OMX_VIDEOSRC_SCLDMA_MEMTYPE eMemType;
    OMX_U16 u16Width;
    OMX_U16 u16Height;
    OMX_U16 u16X;
    OMX_U16 u16Y;
    OMX_U16 u16BufMd;
    OMX_U16 u16BufNum;
    OMX_VIDEOSRC_BASEYC stMemPair[4];
};

typedef struct OMX_VIDEOSRC_SCLDMA_BUFF_TYPE OMX_VIDEOSRC_SCLDMA_BUFF_TYPE;

struct OMX_VIDEOSRC_CAMERA_TUNING_CONFIG
{
    OMX_U32 nSize;
    OMX_VERSIONTYPE nVersion;
    OMX_U32 nCommand;
    OMX_PTR pvCmdBuffer;
    OMX_U32 *pu32Length;
    OMX_S32 nCmdError;
};

typedef struct OMX_VIDEOSRC_CAMERA_TUNING_CONFIG OMX_VIDEOSRC_CAMERA_TUNING_CONFIG;

struct OMX_VIDEOSRC_CAMERA_DEBUGINFO_SIZE
{
    OMX_U32 nSize;
    OMX_VERSIONTYPE nVersion;
    OMX_U32 nDebugInfoSize;
};

typedef struct OMX_VIDEOSRC_CAMERA_DEBUGINFO_SIZE OMX_VIDEOSRC_CAMERA_DEBUGINFO_SIZE;

struct OMX_VIDEOSRC_CAMERA_DEBUGINFO_CONFIG
{
    OMX_U32 nSize;
    OMX_VERSIONTYPE nVersion;
    OMX_PTR pvInfoBufStart;
    OMX_U32 nInfoBufSize;
};

typedef struct OMX_VIDEOSRC_CAMERA_DEBUGINFO_CONFIG OMX_VIDEOSRC_CAMERA_DEBUGINFO_CONFIG;

struct OMX_CONFIG_DROPFRAME
{
    OMX_U32 nSize;
    OMX_VERSIONTYPE nVersion;
    OMX_U32 nPortIndex;
    OMX_U16 nDropFrameCount;
};

typedef struct OMX_CONFIG_DROPFRAME OMX_CONFIG_DROPFRAME;

struct OMX_CONFIG_PRIVACYMASK
{
    OMX_U32 nSize;
    OMX_VERSIONTYPE nVersion;
    OMX_U8 nIdx;
    OMX_BOOL bMask;
    OMX_U16 nWidth;
    OMX_U16 nHeight;
    OMX_U16 nOffsetX;
    OMX_U16 nOffsetY;
};

typedef struct OMX_CONFIG_PRIVACYMASK OMX_CONFIG_PRIVACYMASK;

struct OMX_CONFIG_SENSORRAWSIZE
{
    OMX_U32 nSize;
    OMX_VERSIONTYPE nVersion;
    OMX_COLOR_FORMATTYPE eColorFormat;
    OMX_FRAMESIZETYPE sFrameSize;
};

typedef struct OMX_CONFIG_SENSORRAWSIZE OMX_CONFIG_SENSORRAWSIZE;

struct OMX_PERFLOG_ITEM
{
    OMX_U32 nCount;
    OMX_TICKS nTickMax;
    OMX_TICKS nTickStart;
    OMX_TICKS nTickOverall;
};

typedef struct OMX_PERFLOG_ITEM OMX_PERFLOG_ITEM;

struct PROCFS_PORT_ATTR
{
    OMX_U32 nBufferSize;
    OMX_U32 nBufferCount;
    OMX_U32 nFrameWidth;
    OMX_U32 nFrameHeight;
    OMX_U32 nFrameColor;
    OMX_U32 nFrameBaseY[4];
    OMX_U32 nFrameBaseC[4];
    OMX_U32 nDispWidth;
    OMX_U32 nDispHeight;
    OMX_U32 nCropEn;
    OMX_U32 nCropWidth;
    OMX_U32 nCropHeight;
    OMX_U32 nCropX;
    OMX_U32 nCropY;
    OMX_TICKS nTimeStamp;
    char szQueueLevelAvg[8];
    OMX_U32 nQueueLevel_cur;
    OMX_U32 nQueueContEmptyCount;
    char szLastAbnormTimeEntry[64];
    OMX_TICKS nCallbackTimeMax;
    char szCallbackTimeAvg[8];
};

typedef struct PROCFS_PORT_ATTR PROCFS_PORT_ATTR;

struct OMX_CONFIG_PROCFS
{
    OMX_U32 nDeviceID;
    OMX_U32 nBuffMgmtnum;
    OMX_U32 nCompInactive;
    PROCFS_PORT_ATTR sSubDevOutPort[4];
};

typedef struct OMX_CONFIG_PROCFS OMX_CONFIG_PROCFS;

struct omx_videosrc_component_PrivateType
{
    omx_base_component_PrivateType_FIELDS
    OMX_BOOL bIsCameraReady;
    int hDevDip[2];
    int hDevScaler[2];
    int hDevMsys;
    OMX_VIDEOSRC_HVSP_INPUT_TYPE stOmxHvspInput[2];
    OMX_VIDEOSRC_HVSP_OUTPUT_TYPE stOmxHvspOutput[2];
    OMX_VIDEOSRC_HVSP_SCALE_TYPE stOmxHvspScale[2];
    OMX_GOP_INFO stOmxGopInfo[2];
    OMX_PERFLOG_ITEM sPerformanceLog[8];
    OMX_U32 nExtensionProperty;
    OMX_U32 nPropPortIndex;
    OMX_CONFIG_PROCFS *pProcfsDevData;
    OMX_S32 nRotationDegree;
    OMX_CONFIG_CAPTUREMODETYPE sCamCaptureMode;
    OMX_PARAM_SENSORMODETYPE sCamSensorMode;
    pthread_t UpdateFBThread;
    OMX_BOOL bUpdateFBThreadStart;
    int pollBufferMgmtThreadID;
    pthread_t pollBufferMgmtThread;
    void (*BufferMgmtCallback)(OMX_COMPONENTTYPE *, OMX_BUFFERHEADERTYPE *);
};

typedef struct omx_videosrc_component_PrivateType omx_videosrc_component_PrivateType;

typedef struct omx_videosrc_PortType omx_videosrc_PortType;

struct omx_videosrc_PortType
{
    omx_base_PortType_FIELDS
    OMX_U32 nProperty;
    OMX_VIDEOSRC_HVSP_INPUT_TYPE *pstOmxHvspInput;
    OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pstOmxHvspOutput;
    OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstOmxHvspScale;
    OMX_VIDEOSRC_SCLDMA_BUFF_TYPE stDmaOutBufCfg;
    OMX_U16 nDropFrameCount;
    OMX_TICKS nTimeStampPrevious;
    OMX_U8 nQueueLevelMAX;
    OMX_U8 nQueueLevelMin;
    OMX_U32 nQueueLevelTotal;
    OMX_U32 nQueueLevelTimes;
    OMX_U32 nQueueLevelCount;
    OMX_U32 nQueueContEmptyCount;
    OMX_TICKS nPropPrevTimeStamp;
    OMX_U8 nPropDiffCount;
    volatile OMX_U32 nFlags;
    pthread_mutex_t data_mutex;
    tsem_t *pDipTrigSem;
    omx_videosrc_PortType *pSlavePort;
    omx_videosrc_PortType *pPortDetached;
    omx_videosrc_PortType *pNextPort;
    void (*BufferAppCallback)(OMX_COMPONENTTYPE *, OMX_BUFFERHEADERTYPE *, OMX_BUFFERHEADERTYPE *);
    FramerateCounterCtx *pstFrameRateCountCtx;
    FrameRate stTargetFramerate;
};

#endif
