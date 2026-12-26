#ifndef _HAL_SCL_DEBUG_H_
#define _HAL_SCL_DEBUG_H_

#include "mi_scl_impl_datatype.h"

void HAL_SCL_DEBUG_DumpCmdqTimeOutBankInfo(MI_SCL_IMPL_DevRes_t *pstDevRes);

MI_SCL_IMPL_ChnRes_t *MI_SCL_DEBUG_LockChn(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId);

void MI_SCL_DEBUG_UnlockChn(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId);

#endif
