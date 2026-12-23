#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_PUB_MHAL_JPE_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_PUB_MHAL_JPE_H_

#include "../../../../include/common/mhal_common.h"
#include "mhal_venc.h"

MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle);

MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle);

#endif
