#ifndef _MI_VIF_PLATFORM_H_
#define _MI_VIF_PLATFORM_H_


#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"

MI_BOOL MI_VIF_PLATFORM_OutputPortSupport(MI_VIF_PORT PortId);

MI_BOOL MI_VIF_PLATFORM_DevPixelSupport(MI_SYS_PixelFormat_e ePixel);

MI_BOOL MI_VIF_PLATFORM_OutputPortPixelSupport(MI_VIF_PORT PortId, MI_SYS_PixelFormat_e ePixel);

#endif
