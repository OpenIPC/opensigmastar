#ifndef _IQSERVER_HDR_H_
#define _IQSERVER_HDR_H_

#include "mi_common_datatype.h"

/* An HDR picture has as many exposures as its mask has bits, and the tool gets the mask. */
#define IQSERVER_HDR_COUNT(mask) MI_IQSERVER_GetHdrImageCount(mask)
#define IQSERVER_SET_HDR(info, mode, mask)                          \
    do                                                              \
    {                                                               \
        (info).u32HdrMode = (mode);                                 \
        (info).u32HDRExposureMask = (info).u32HdrMode ? (mask) : 0; \
    } while (0)

MI_U32 MI_IQSERVER_GetHdrImageCount(MI_U32 u32HDRExposureMask);

#endif
