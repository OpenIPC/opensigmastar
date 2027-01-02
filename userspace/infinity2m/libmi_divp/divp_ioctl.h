#ifndef _DIVP_IOCTL_H_
#define _DIVP_IOCTL_H_

#include <sys/ioctl.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_divp_datatype.h"

typedef struct MI_DIVP_ChnAttrParams_s
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnAttr_t stChnAttr;
} MI_DIVP_ChnAttrParams_t;

typedef struct MI_DIVP_OutputPortAttrParams_s
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_OutputPortAttr_t stOutputPortAttr;
} MI_DIVP_OutputPortAttrParams_t;

typedef struct MI_DIVP_DirectBufParams_s
{
    MI_DIVP_DirectBuf_t stSrcBuf;
    MI_DIVP_DirectBuf_t stDstBuf;
    MI_SYS_WindowRect_t stSrcCrop;
} MI_DIVP_DirectBufParams_t;

#define MI_DIVP_CREATE_CHN           _IOW('i', 0, MI_DIVP_ChnAttrParams_t)
#define MI_DIVP_DESTROY_CHN          _IOW('i', 1, MI_DIVP_CHN)
#define MI_DIVP_SET_CHN_ATTR         _IOW('i', 2, MI_DIVP_ChnAttrParams_t)
#define MI_DIVP_GET_CHN_ATTR         _IOWR('i', 3, MI_DIVP_ChnAttrParams_t)
#define MI_DIVP_START_CHN            _IOW('i', 4, MI_DIVP_CHN)
#define MI_DIVP_STOP_CHN             _IOW('i', 5, MI_DIVP_CHN)
#define MI_DIVP_SET_OUTPUT_PORT_ATTR _IOW('i', 6, MI_DIVP_OutputPortAttrParams_t)
#define MI_DIVP_GET_OUTPUT_PORT_ATTR _IOWR('i', 7, MI_DIVP_OutputPortAttrParams_t)
#define MI_DIVP_REFRESH_CHN          _IOW('i', 8, MI_DIVP_CHN)
#define MI_DIVP_STRETCH_BUF          _IOW('i', 9, MI_DIVP_DirectBufParams_t)

#endif
