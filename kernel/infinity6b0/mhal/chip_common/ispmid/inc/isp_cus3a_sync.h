#ifndef _MHAL_CHIP_COMMON_ISPMID_INC_ISP_CUS3A_SYNC_H_
#define _MHAL_CHIP_COMMON_ISPMID_INC_ISP_CUS3A_SYNC_H_

#include "../../cus3a/drv/pub/cus3a_common.h"

void IspmidFrameEvent(unsigned int nCh, unsigned int nType);

void IspmidAlgoEvent(unsigned int nCh, CUS3A_ALGO_TYPE_e eType, unsigned char bEn);

#endif
