#ifndef _OMX_JPEGENC_ENCODER_H_
#define _OMX_JPEGENC_ENCODER_H_

#include "OMX_Types.h"
#include "OMX_IVCommon.h"
#include "OMX_Core.h"
#include "OMX_Component.h"

struct OMX_JPEGENCODERTYPE
{
    OMX_ERRORTYPE (*pfInit)(OMX_COMPONENTTYPE *);
    OMX_ERRORTYPE (*pfDeinit)(OMX_COMPONENTTYPE *);
    OMX_ERRORTYPE (*pfEnable)(OMX_COMPONENTTYPE *, OMX_BOOL);
    void (*pfBufferMgmtCallback)(OMX_COMPONENTTYPE *, OMX_BUFFERHEADERTYPE *, OMX_BUFFERHEADERTYPE *);
    OMX_BOOL (*pfIsSupportedFormat)(OMX_COLOR_FORMATTYPE);
    OMX_U32 (*pCalculateRawSize)(OMX_COLOR_FORMATTYPE, OMX_U32, OMX_U32);
};

typedef struct OMX_JPEGENCODERTYPE OMX_JPEGENCODERTYPE;

#endif
