#ifndef _INTERFACE_SRC_DIVP_DIVP_IOCTL_H_
#define _INTERFACE_SRC_DIVP_DIVP_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_divp_datatype.h"
#include "mi_sys_datatype.h"

struct MI_DIVP_ChnAttrParams_s
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnAttr_t stChnAttr;
};

typedef struct MI_DIVP_ChnAttrParams_s MI_DIVP_ChnAttrParams_t;

struct MI_DIVP_OutputPortAttrParams_s
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_OutputPortAttr_t stOutputPortAttr;
};

typedef struct MI_DIVP_OutputPortAttrParams_s MI_DIVP_OutputPortAttrParams_t;

struct MI_DIVP_DirectBufParams_s
{
    MI_DIVP_DirectBuf_t stSrcBuf;
    MI_DIVP_DirectBuf_t stDstBuf;
    MI_SYS_WindowRect_t stSrcCrop;
};

typedef struct MI_DIVP_DirectBufParams_s MI_DIVP_DirectBufParams_t;

#endif
