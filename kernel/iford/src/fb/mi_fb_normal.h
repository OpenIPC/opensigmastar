#ifndef _IMPL_FB_MI_FB_NORMAL_H_
#define _IMPL_FB_MI_FB_NORMAL_H_

#include "mi_common_datatype.h"
#include "mi_fb_impl_datatype.h"

MI_FB_IMPL_Device_t *MI_FB_NORMAL_CreateDevice(MI_BOOL bSupportCursor);

MI_S32 MI_FB_NORMAL_DestroyDevice(MI_FB_IMPL_Device_t *pstDevice);

#endif
