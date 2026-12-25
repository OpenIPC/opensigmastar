#ifndef _IMPL_DEBUG_MI_DEBUG_H_
#define _IMPL_DEBUG_MI_DEBUG_H_

#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_common_datatype.h"

typedef void (*MI_DEBUG_MoniterCbFunc_t)(void *);

MI_U32 MI_DEBUG_RegisterMoniter(MI_DEBUG_MoniterCbFunc_t pCb, void *pData, MI_U32 u32Msec);

MI_U32 MI_DEBUG_UnRegisterMoniter(MI_DEBUG_MoniterCbFunc_t pCb);

void MI_DEBUG_Sys_Init(void);

void MI_DEBUG_Sys_DeInit(void);

void MI_SYS_Dump_Common_Info_Init(void);

void MI_SYS_Dump_Common_Info_DeInit(void);

void MI_DEBUG_Shadow_Init(void);

void MI_DEBUG_Shadow_DeInit(void);

void MI_DEBUG_Sensor_Init(void);

void MI_DEBUG_Sensor_DeInit(void);

void MI_DEBUG_VIF_Init(void);

void MI_DEBUG_VIF_DeInit(void);

void MI_DEBUG_Rgn_Init(void);

void MI_DEBUG_Rgn_DeInit(void);

void MI_DEBUG_Disp_Init(void);

void MI_DEBUG_Disp_DeInit(void);

void MI_DEBUG_Wbc_Init(void);

void MI_DEBUG_Wbc_DeInit(void);

void MI_DEBUG_Venc_Init(void);

void MI_DEBUG_Venc_DeInit(void);

void MI_DEBUG_Ive_Init(void);

void MI_DEBUG_Ive_DeInit(void);

void MI_DEBUG_Fb_Init(void);

void MI_DEBUG_Fb_DeInit(void);

void MI_DEBUG_Ai_Init(void);

void MI_DEBUG_Ai_DeInit(void);

void MI_DEBUG_Ao_Init(void);

void MI_DEBUG_Ao_DeInit(void);

void MI_DEBUG_Scl_Init(void);

void MI_DEBUG_Scl_DeInit(void);

void MI_DEBUG_Isp_Init(void);

void MI_DEBUG_Isp_DeInit(void);

void MI_DEBUG_Ldc_Init(void);

void MI_DEBUG_Ldc_DeInit(void);

void MI_DEBUG_VDISP_Init(void);

void MI_DEBUG_VDISP_DeInit(void);

void MI_IPU_Debug_Init(void);

void MI_IPU_Debug_DeInit(void);

MI_S32 MI_SYS_Proc_Debug_Register(MI_ModuleId_e eModuleId, mi_sys_ModuleDevProcfsOps_t *pRegFunc, void ***pModParam);

void MI_SYS_Proc_Debug_UnRegister(MI_ModuleId_e eModuleId);

MI_S32 MI_SYS_Proc_Debug_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);

int mi_debug_init(void);

void mi_debug_exit(void);

#endif
