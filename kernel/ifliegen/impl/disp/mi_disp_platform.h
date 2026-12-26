#ifndef _MI_DISP_PLATFORM_H_
#define _MI_DISP_PLATFORM_H_

typedef struct MI_DISP_IMPL_InterfaceCapability_s MI_DISP_IMPL_InterfaceCapability_t;

#include "mi_common_datatype.h"
#include "mi_disp_datatype.h"

MI_BOOL MI_DISP_PLATFORM_SupportCmdq(void);

MI_BOOL MI_DISP_PLATFORM_SupportInterface(MI_DISP_Interface_e eInterface);

void MI_DISP_PLATFORM_SetSupportTiming(MI_DISP_Interface_e eInterface, MI_DISP_IMPL_InterfaceCapability_t *pstInterfaceCapability);

#endif
