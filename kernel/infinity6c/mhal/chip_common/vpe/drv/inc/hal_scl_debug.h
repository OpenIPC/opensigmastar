#ifndef _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_DEBUG_H_
#define _MHAL_CHIP_COMMON_VPE_DRV_INC_HAL_SCL_DEBUG_H_

#include "mi_common_datatype.h"

extern MI_U32 g_u32DbgMsgLv;

#define HAL_SCL_ERR(fmt, args...) CamOsPrintf(KERN_WARNING "\033[1;31m" fmt "\033[m", ##args)

#endif
