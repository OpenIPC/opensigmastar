#ifndef _OMX_JPEGENC_COMPONENT_H_
#define _OMX_JPEGENC_COMPONENT_H_

#include <pthread.h>
#include "tsemaphore.h"
#include "rate_control.h"
#include "queue.h"
#include "omx_jpegenc_fifo.h"
#include "omx_jpegenc_encoder.h"
#include "omx_base_port.h"
#include "omx_base_filter.h"
#include "extension_struct.h"
#include "OMX_Video.h"
#include "OMX_Types.h"
#include "OMX_Image.h"
#include "OMX_IVCommon.h"
#include "OMX_Core.h"
#include "OMX_Component.h"

typedef enum
{
    JPE_ENC_IDLE_STATE = 0,
    JPE_ENC_BUSY_STATE = 1,
    JPE_ENC_FRAME_DONE_STATE = 2,
    JPE_ENC_OUTBUF_FULL_STATE = 3,
    JPE_ENC_INBUF_FULL_STATE = 4,
    JPE_ENC_OUTBUF_ISP_FULL_STATE = 255,
} JpeEncState_e;

struct IJPE_HW_ENC_PRIVATE_DATA
{
    OMX_BOOL enable;
    pthread_mutex_t mutex;
    int dev;
    JpeEncState_e state;
    OMX_PTR pIspData;
    OMX_U32 nIspSize;
};

typedef struct IJPE_HW_ENC_PRIVATE_DATA IJPE_HW_ENC_PRIVATE_DATA;

struct PORT_PARAM
{
    OMX_U32 nBufferCountActual;
    OMX_U32 nBufferSize;
    char cMIMEType[128];
    OMX_U32 nFrameWidth;
    OMX_U32 nFrameHeight;
    OMX_U32 nBitrate;
    OMX_U32 nFrameCount;
    OMX_U32 xFramerate;
    OMX_U32 nOffset;
    OMX_U32 nBufferAlignment;
    OMX_U32 nBufferAddrOffset;
    union
    {
        OMX_IMAGE_CODINGTYPE eImageCompressionFormat;
        OMX_VIDEO_CODINGTYPE eVideoCompressionFormat;
    } eCompressionFormat;
    OMX_COLOR_FORMATTYPE eColorFormat;
};

struct ENCODER_PARAM
{
    OMX_BOOL bIspDebugMode;
    OMX_U32 nQFactor;
    OMX_JPE_BYPASS_MODE eBypassStatus;
    OMX_U32 nAlignWidth;
    OMX_U32 nAlignHeight;
};

typedef struct __JPE_PROCFS_MMAP JPE_PROCFS_MMAP;

struct __JPE_PROCFS_MMAP
{
    struct PORT_PARAM sPortParam[2];
    struct ENCODER_PARAM sEncParam;
};

struct omx_jpegenc_component_PrivateType
{
    omx_base_filter_PrivateType_FIELDS
    OMX_U32 nCodingType;
    OMX_U8 pbyQTable[2][64];
    OMX_U32 nQFactor;
    OMX_JPEGENCODERTYPE *pEncoder;
    OMX_PTR pEncoderPrivate;
    JPEGENC_FIFO IspDataFifo;
    OMX_U32 nCompId;
    OMX_U32 nInputFrameCount;
    OMX_U32 nOutputFrameCount;
    FramerateCounterCtx sFpsCountCtx;
    OMX_JPE_BYPASS_MODE eBypassStatus;
    OMX_STRING pDevName;
    JPE_PROCFS_MMAP *pProcfsData;
    OMX_U32 nAlignWidth;
    OMX_U32 nAlignHeight;
    OMX_CONFIG_JPEG_NEWSEQ sNewSeq;
    OMX_BOOL bChangedNewSeq;
    OMX_CONFIG_MJPG_FPS sFps;
    pthread_mutex_t config_mutex;
};

typedef struct omx_jpegenc_component_PrivateType omx_jpegenc_component_PrivateType;

OMX_ERRORTYPE omx_jpegenc_component_Constructor(OMX_COMPONENTTYPE *pOmxStandComp, OMX_STRING cComponentName);
OMX_ERRORTYPE omx_jpegenc_component_Destructor(OMX_COMPONENTTYPE *pOmxStandComp);
OMX_BOOL omx_jpegenc_component_GetIspDebugData(omx_jpegenc_component_PrivateType *, OMX_PTR *, OMX_U32 *);
OMX_U32 omx_jpegenc_component_EstimateJpegSize(OMX_U32 nRawSize, OMX_U32 nQScaleBase, OMX_U32 nQSacle);

#endif
