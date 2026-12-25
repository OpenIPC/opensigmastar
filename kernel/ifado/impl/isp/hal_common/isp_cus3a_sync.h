#ifndef _IMPL_ISP_HAL_COMMON_ISP_CUS3A_SYNC_H_
#define _IMPL_ISP_HAL_COMMON_ISP_CUS3A_SYNC_H_

#include <linux/types.h>
#include "../../../interface/include/cus3a/isp_cus3a_if.h"

void LIBCAMERA_POLL_IspmidConfigFrameEvent(u32 nDev, u32 nCh, u32 u3aMask);

void LIBCAMERA_POLL_IspmidFrameEvent(u32 nDev, u32 nCh, u32 u3aMask);

void LIBCAMERA_POLL_IspmidAlgoEvent(u32 nDev, u32 nCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);

void LIBCAMERA_POLL_IspmidReopenEvent(u32 nDev, u32 nCh);

void LIBCAMERA_POLL_IspmidResumeEvent(u32 nDev, u32 nCh);

#endif
