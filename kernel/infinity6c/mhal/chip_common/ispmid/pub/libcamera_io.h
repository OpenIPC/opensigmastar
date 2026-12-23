#ifndef _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_IO_H_
#define _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_IO_H_

#include <linux/types.h>

s32 MS_CAM_IspApiSet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData);

s32 MS_CAM_IspApiGet(u32 nDevId, u32 nChannel, u32 nCtlID, u32 nSize, void *pData);

typedef struct
{
    s32 (*fpIspApiSet)(u32, u32, u32, void *);
    s32 (*fpIspApiGet)(u32, u32, u32, void *);
} IspCmdFilter_t;

#endif
