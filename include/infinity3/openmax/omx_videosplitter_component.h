#ifndef _OMX_VIDEOSPLITTER_COMPONENT_H_
#define _OMX_VIDEOSPLITTER_COMPONENT_H_

#include <pthread.h>
#include "tsemaphore.h"
#include "rate_control.h"
#include "queue.h"
#include "omx_mst_private.h"
#include "omx_base_port.h"
#include "omx_base_component.h"
#include "mdrv_scldma_io_i3_st.h"
#include "mdrv_msys_io_st.h"
#include "extension_struct.h"
#include "OMX_Video.h"
#include "OMX_Types.h"
#include "OMX_IVCommon.h"
#include "OMX_Core.h"
#include "OMX_Component.h"

enum OMX_VSPL_PORTCAP
{
    OMX_VSPL_PORTCAP_NONE = 0,
    OMX_VSPL_PORTCAP_BIND2GROUP = 1,
};

typedef enum OMX_VSPL_PORTCAP OMX_VSPL_PORTCAP;
enum OMX_VSPL_PRIVATE_ID
{
    OMX_VSPL_PRIVATE_ID_SCLDMA = 0,
    OMX_VSPL_PRIVATE_ID_HVSP = 1,
};

struct OMX_CONFIG_VSPL_REUSE_SRC_BUF
{
    OMX_U32 nSize;
    OMX_VERSIONTYPE nVersion;
    OMX_U32 nReusePortIndex;
};

typedef struct OMX_CONFIG_VSPL_REUSE_SRC_BUF OMX_CONFIG_VSPL_REUSE_SRC_BUF;

struct OMX_CONFIG_VSPL_PORTCAP
{
    OMX_U32 nSize;
    OMX_VERSIONTYPE nVersion;
    OMX_U32 nPortIndex;
    OMX_VSPL_PORTCAP ePortCap;
};

typedef struct OMX_CONFIG_VSPL_PORTCAP OMX_CONFIG_VSPL_PORTCAP;

struct OMX_PERFLOG_VSPL
{
    OMX_U32 nCount;
    OMX_TICKS nTickMax;
    OMX_TICKS nTickStart;
    OMX_TICKS nTickOverall;
};

typedef struct OMX_PERFLOG_VSPL OMX_PERFLOG_VSPL;

struct PROCFS_PORT_ATTR_LITE
{
    OMX_U32 nBufferSize;
    OMX_U32 nBufferCount;
    OMX_U32 nFrameWidth;
    OMX_U32 nFrameHeight;
    OMX_COLOR_FORMATTYPE nFrameColor;
    OMX_U32 nFrameBaseY;
    OMX_U32 nFrameBaseC;
    OMX_TICKS nTimeStamp;
    OMX_TICKS nCallbackTimeMax;
    char szCallbackTimeAvg[8];
};

typedef struct PROCFS_PORT_ATTR_LITE PROCFS_PORT_ATTR_LITE;

struct OMX_CONFIG_PROCFS_VSPL
{
    OMX_U32 nDeviceID;
    OMX_U32 nBuffMgmtnum;
    OMX_U32 nCompInactive;
    PROCFS_PORT_ATTR_LITE sSubDevPorts[5];
};

typedef struct OMX_CONFIG_PROCFS_VSPL OMX_CONFIG_PROCFS_VSPL;

struct OMX_SCLDMA_BASEYC
{
    OMX_U32 u32Base_Y;
    OMX_U32 u32Base_C;
};

typedef struct OMX_SCLDMA_BASEYC OMX_SCLDMA_BASEYC;

struct OMX_VIDEOSPILTTER_SCLDMA_BUFF_TYPE
{
    OMX_COLOR_FORMATTYPE eColor;
    OMX_U16 u16Width;
    OMX_U16 u16Height;
    OMX_U16 u16BufMd;
    OMX_U16 u16BufNum;
    OMX_SCLDMA_BASEYC *stMemPair;
};

typedef struct OMX_VIDEOSPILTTER_SCLDMA_BUFF_TYPE OMX_VIDEOSPILTTER_SCLDMA_BUFF_TYPE;

struct omx_videosplitter_PrivateType
{
    omx_base_component_PrivateType_FIELDS
    OMX_VIDEO_PARAM_MPEG4TYPE pVideoMpeg4;
    OMX_VIDEO_PARAM_AVCTYPE pVideoAVC;
    OMX_BOOL avcodecReady;
    OMX_U16 minBufferLength;
    OMX_S32 isFirstBuffer;
    OMX_S32 isNewBuffer;
    OMX_U32 video_encoding_type;
    OMX_CONFIG_PROCFS_VSPL *pProcfsDevData;
    OMX_VSPL_PORTCAP ePortCapability[5];
    OMX_BOOL bReuseEnabled;
    OMX_U32 nReusePortIndex;
    pthread_t UpdateFBThread;
    OMX_BOOL bUpdateFBThreadStart;
    OMX_BOOL isLastPort;
    int sysfd;
    int memfd;
    int hvsp3fd;
    int SCLDMA3fd;
    ST_IOCTL_SCLDMA_LOCK_CONFIG sPrivateLockConfig;
    OMX_PERFLOG_VSPL sPerformanceLog[5];
    MS_MEM_INFO sMemInfo;
    MSYS_DMEM_INFO sMsysMem[5][10];
    OMX_U32 uMemSize[5];
    OMX_U8 *pMmapPtr[5][10];
    OMX_U32 nInstanceIndex;
    void (*BufferMgmtCallback)(OMX_COMPONENTTYPE *, OMX_BUFFERHEADERTYPE *, OMX_BUFFERHEADERTYPE *, OMX_BOOL);
};

typedef struct omx_videosplitter_PrivateType omx_videosplitter_PrivateType;

struct omx_videosplitter_PortType
{
    omx_base_PortType_FIELDS
    OMX_U32 nProperty;
    OMX_VIDEOSPILTTER_SCLDMA_BUFF_TYPE stDmaOutBufCfg;
    FramerateCounterCtx *pstFrameRateCountCtx;
    FrameRate stTargetFramerate;
};

typedef struct omx_videosplitter_PortType omx_videosplitter_PortType;

#endif
