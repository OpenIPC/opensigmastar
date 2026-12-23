#ifndef _MHAL_CHIP_COMMON_ISPMID_INC_ISP_CUS3A_SYNC_H_
#define _MHAL_CHIP_COMMON_ISPMID_INC_ISP_CUS3A_SYNC_H_

#include "../../cus3a/drv/pub/cus3a_common.h"
#include <linux/types.h>

void IspmidFrameEvent(u32 nDev, u32 nCh, u32 nType);

void IspmidAlgoEvent(u32 nDev, u32 nCh, CUS3A_ALGO_TYPE_e eType, u8 bEn);

void IspmidReopenEvent(u32 nDev, u32 nCh);

void IspmidDebugEvent(u32 nDev, u16 uCh, u16 uCtrl, u32 uParam);

#endif
