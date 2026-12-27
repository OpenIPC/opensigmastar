#ifndef _MI_DEBUG_SYS_PROC_H_
#define _MI_DEBUG_SYS_PROC_H_

#include "mi_common_datatype.h"
#include "mi_sys_common_param.h"
#include "mi_sys_impl.h"
#include "mi_sys_internal_rel.h"

extern MI_SYS_COMMON_ModRefDbgParam_t *g_pstSysModRefDbgParam;

void MI_SYS_Proc_Debug_Init(void);

void MI_SYS_Proc_Debug_Deinit(void);

MI_S32 MI_SYS_Proc_DevOnPrintOutSeqWrite(mi_sys_DebugHandle_t handle, char *data, ...);

MI_S32 MI_SYS_Proc_DevOnPrintOutVprintk(mi_sys_DebugHandle_t handle, char *data, ...);

int MI_SYS_Mma_HeapInfoShow(void);

MI_S32 MI_SYS_Proc_DevDumpInputportCommonInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpOutputportCommonInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpDevCommonInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpChnCommonInfo(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData);

void MI_SYS_Dump_Frc_Inputport(MI_SYS_IMPL_InputPort_t *pstInputPort);

void MI_SYS_Dump_Frc_Outputport(MI_SYS_IMPL_OutputPort_t *pstOutputPort);

#endif
