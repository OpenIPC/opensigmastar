#ifndef _MI_FB_NORMAL_H_
#define _MI_FB_NORMAL_H_

typedef struct MI_FB_IMPL_Device_s MI_FB_IMPL_Device_t;

#include "mi_common_datatype.h"

MI_FB_IMPL_Device_t *MI_FB_NORMAL_CreateDevice(MI_BOOL bSupportCursor);

MI_S32 MI_FB_NORMAL_DestroyDevice(MI_FB_IMPL_Device_t *pstDevice);

#endif
