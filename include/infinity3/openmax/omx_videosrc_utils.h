#ifndef _OMX_VIDEOSRC_UTILS_H_
#define _OMX_VIDEOSRC_UTILS_H_

#include "OMX_Types.h"

struct MS_TIME_LOG
{
    OMX_U32 nTimes[1024];
    OMX_U16 nCount;
    OMX_U8 strName[16];
};

typedef struct MS_TIME_LOG MS_TIME_LOG;

#endif
