#ifndef _IMPL_ISP_HAL_COMMON_LIBCAMERA_IO_H_
#define _IMPL_ISP_HAL_COMMON_LIBCAMERA_IO_H_

#include "ms_platform.h"

typedef struct
{
    s32 (*fpIspApiSet)(u32, u32, u32, void *);
    s32 (*fpIspApiGet)(u32, u32, u32, void *);
} IspCmdFilter_t;

#endif
