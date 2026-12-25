#ifndef _IMPL_DEBUG_MI_DEBUG_H_
#define _IMPL_DEBUG_MI_DEBUG_H_

#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_common_datatype.h"

void MI_DEBUG_Sensor_Init(void);

void MI_DEBUG_Sensor_DeInit(void);

void MI_DEBUG_VIF_Init(void);

void MI_DEBUG_VIF_DeInit(void);

void MI_DEBUG_Rgn_Init(void);

void MI_DEBUG_Rgn_DeInit(void);

void MI_DEBUG_Venc_Init(void);

void MI_DEBUG_Venc_DeInit(void);

void MI_DEBUG_Scl_Init(void);

void MI_DEBUG_Scl_DeInit(void);

void MI_DEBUG_Isp_Init(void);

void MI_DEBUG_Isp_DeInit(void);

MI_S32 MI_SYS_Proc_Debug_Register(MI_ModuleId_e eModuleId, mi_sys_ModuleDevProcfsOps_t *pRegFunc, void ***pModParam);

void MI_SYS_Proc_Debug_UnRegister(MI_ModuleId_e eModuleId);

int mi_debug_init(void);

void mi_debug_exit(void);

#endif
