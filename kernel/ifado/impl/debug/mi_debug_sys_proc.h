#ifndef _IMPL_DEBUG_MI_DEBUG_SYS_PROC_H_
#define _IMPL_DEBUG_MI_DEBUG_SYS_PROC_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../sys/mi_sys_common_param.h"

extern MI_SYS_ModRefDbgParam_t *g_pstSysModRefDbgParam;

MI_S32 MI_SYS_Proc_DevOnPrintOutVprintk(MI_SYS_DEBUG_HANDLE_t handle, char *data, ...);

int MI_SYS_Mma_HeapInfoShow(void);

MI_S32 MI_SYS_Proc_DevDumpInputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpOutputportCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpDevCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

MI_S32 MI_SYS_Proc_DevDumpChnCommonInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);

void MI_SYS_Dump_Frc_Inputport(MI_SYS_InputPort_t *pstInputPort);

void MI_SYS_Dump_Frc_Outputport(MI_SYS_OutputPort_t *pstOutputPort);

#endif
